#include <astralib/astra.h>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/constants.hpp>
#include <build_frame.h>
#include <algorithm>
#include <functional>

namespace astra {
    // for editing mesh data
    void rebuild_matrix(transform& t) {
        glm::mat4 model_matrix = glm::translate(glm::mat4(1.0f), t.position);

        if (t.rotation.x != 0.0f)
            model_matrix = glm::rotate(model_matrix, t.rotation.x, glm::vec3(1.0f, 0.0f, 0.0f));
        if (t.rotation.y != 0.0f)
            model_matrix = glm::rotate(model_matrix, t.rotation.y, glm::vec3(0.0f, 1.0f, 0.0f));
        if (t.rotation.z != 0.0f)
            model_matrix = glm::rotate(model_matrix, t.rotation.z, glm::vec3(0.0f, 0.0f, 1.0f));
        
        model_matrix = glm::scale(model_matrix, t.scale);
        t.matrix = model_matrix;
    }
    static glm::mat4 make_world(const transform& placement) {
        glm::mat4 camera_world = glm::translate(glm::mat4(1.0f), placement.position);

        if (placement.rotation.y != 0.0f)
            camera_world = glm::rotate(camera_world, placement.rotation.y, glm::vec3(0.0f, 1.0f, 0.0f));
        if (placement.rotation.x != 0.0f)
            camera_world = glm::rotate(camera_world, placement.rotation.x, glm::vec3(1.0f, 0.0f, 0.0f));
        if (placement.rotation.z != 0.0f)
            camera_world = glm::rotate(camera_world, placement.rotation.z, glm::vec3(0.0f, 0.0f, 1.0f));
        return camera_world;
    }
    static glm::mat4 make_view(const transform& placement) {
        return glm::inverse(make_world(placement));
    }


    void build_frame(render_queue& queue) {
        queue.commands.clear(); // we still need the memory as its reused alot, so we clear it instead of replacing it
        queue.active_camera.reset();
        queue.point_lights.clear();
        queue.directional_lights.clear();

        for (entity entity_id = 0; entity_id < names.size(); entity_id++) {
            auto* ref = try_get<mesh_ref>(entity_id);
            auto* found = try_get<transform>(entity_id);
            if (auto* lens = try_get<camera>(entity_id);
                lens && found && !queue.active_camera
                && lens->fov > 0.0f && lens->fov < glm::pi<float>()
                && lens->near_plane > 0.0f
                && lens->far_plane > lens->near_plane ) {
                // this never fails to confuse me
                queue.active_camera = frame_camera{make_view(*found), found->position, *lens};
            }
            if (auto* bulb = try_get<point_light>(entity_id);
            bulb && found && queue.point_lights.size() < max_point_lights)
                queue.point_lights.push_back({found->position, bulb->color,
                    bulb->casts_shadows, bulb->shadow_range});

            if (auto* sun = try_get<directional_light>(entity_id);
                sun && found && queue.directional_lights.size() < max_directional_lights)  // here comes the sun
                queue.directional_lights.push_back({
                    glm::normalize(-glm::vec3(make_world(*found)[2])),  // the direction the entity faces
                    sun->color, 
                    sun->casts_shadows});

            if (!ref || !found || !ref->shared) {continue; }
                rebuild_matrix(*found);
                queue.commands.push_back({ref->shared, found->matrix, ref->shader});
            }
            // sort is a very neat function
            // AA BB AA BB becomes AA AA BB BB, saves alot of time..although does use a bit more cpu but its fiiiiine
            std::sort(queue.commands.begin(), queue.commands.end(),
            [](const draw_command& first, const draw_command& second) {
                if (first.shader.index != second.shader.index) return first.shader.index < second.shader.index;
                return std::less<const model*>{}(first.shared, second.shared);
            });
        }
    }