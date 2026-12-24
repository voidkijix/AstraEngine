#include <astralib/astra.h>
#include <glm/gtc/matrix_transform.hpp>
#include <build_frame.h>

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
}