#pragma once
#include <string>
#include <glm/glm.hpp>

namespace astra {
    struct mesh {
        std::vector<glm::vec3> instance_position;
        std::vector<glm::vec3> instance_rotation;
        std::vector<glm::vec3> instance_scale;
        std::vector<glm::mat4> instance_model;
        unsigned int VAO;
        unsigned int VBO;   
        unsigned int EBO;
        unsigned int instance_VBO = 0;
        unsigned int vao_list;
        unsigned int index_count;
        unsigned int texture_ID;
        std::vector<glm::mat4> instance_models;
    };

    // initilization related
    void init(); //initalites the window and some glfw settings
    
    // obj/mesh related
    mesh* get_mesh(const std::string& alias);
    struct mesh_editor {
        mesh* target;

        mesh_editor& rotate(const glm::vec3& delta_degrees);
        mesh_editor& set_rotation(const glm::vec3& new_degrees);
        mesh_editor& move(const glm::vec3& delta);
        mesh_editor& set_position(const glm::vec3& new_position);
    };
    void obj_add( // adds an object
        const std::string&filepath, 
        const std::string& texturepath, 
        const glm::vec3& position, 
        const glm::vec3& rotation, // in degress
        const std::string& alias);
    mesh_editor edit_obj(const std::string& alias);

    // render related
    bool is_render_running(); // a boolean for when the render is running
    void render(bool debug);  // the render func, the bool is for wireframes
    // window/context related
    void make_context_current();  // helper function to handle contexts/windows
    void release_context();  // helper function to handle contexts/windows
    // not done
    void cleanup();
    bool should_close();
}