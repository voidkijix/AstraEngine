#include <astralib/astra.h>
#include <glm/gtc/matrix_transform.hpp>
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
    void build_frame(render_queue& queue) {
        queue.commands.clear(); // we still need the memory as its reused alot, so we clear it instead of replacing it

        for (entity entity_id = 0; entity_id < names.size(); entity_id++) {
            auto* ref = try_get<mesh_ref>(entity_id);
            auto* found = try_get<transform>(entity_id);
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