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
    static glm::mat4 make_view(const transform& placement) {
        glm::mat4 camera_world = glm::translate(glm::mat4(1.0f), placement.position);

        if (placement.rotation.y != 0.0f)
            camera_world = glm::rotate(camera_world, placement.rotation.y, glm::vec3(0.0f, 1.0f, 0.0f));
        if (placement.rotation.x != 0.0f)
            camera_world = glm::rotate(camera_world, placement.rotation.x, glm::vec3(1.0f, 0.0f, 0.0f));
        if (placement.rotation.z != 0.0f)
            camera_world = glm::rotate(camera_world, placement.rotation.z, glm::vec3(0.0f, 0.0f, 1.0f));
        return glm::inverse(camera_world);
    }
    void build_frame(render_queue& queue) {
        queue.commands.clear(); // we still need the memory as its reused alot, so we clear it instead of replacing it
        queue.active_camera.reset();
        queue.active_light.reset();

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
            if (auto* bulb = try_get<light>(entity_id);
                bulb && found && !queue.active_light )
                queue.active_light = frame_light{found->position, bulb->color};
            if (!ref || !found || !ref->shared) {continue; }
                rebuild_matrix(*found);
                queue.commands.push_back({ref->shared, found->matrix});
            }
            // sort is a very neat function
            // AA BB AA BB becomes AA AA BB BB, saves alot of time..although does use a bit more cpu but its fiiiiine
            std::sort(queue.commands.begin(), queue.commands.end(),
            [](const draw_command& first, const draw_command& second) {
                return std::less<const model*>{}(first.shared, second.shared);
            });
        }
    }