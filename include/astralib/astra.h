#pragma once
#include <string>
#include <cstdint>
#include <vector>
#include <optional>  
#include <glm/glm.hpp>
#include <iostream>
#include <cstdlib>

namespace astra {
    // entity itself ---
    using entity = uint32_t;
    inline std::vector<std::string> names;

    inline entity add_entity(const std::string& name) {
        names.push_back(name);
        return static_cast<entity>(names.size() - 1);
    }
    
    inline entity find_entity(const std::string& name) {
        for (entity entity_id = 0; entity_id < names.size(); entity_id++)
        if (names[entity_id] == name) return entity_id;
        std::cerr << "no entity named \"" << name << "\"\n";
        std::abort();
    }
    // components ---
    // i keep forgetting order metters so remember, pos-rot-scale-matrix
    struct transform {
        glm::vec3 position{0.0f};
        glm::vec3 rotation{0.0f}; // rad cus i also keep forgetting that
        glm::vec3 scale{1.0f};
        glm::mat4 matrix{1.0f};
    };

    struct model {
        unsigned int VAO;   
        unsigned int VBO; 
        unsigned int EBO; 
        unsigned int instance_VBO = 0; 
        unsigned int index_count;
        unsigned int texture_ID;
        std::string path;
    };

    struct mesh_ref {
        model* shared = nullptr;
    };

    template <class component_type>
    struct pool {
        std::vector<std::optional<component_type>> items;
    };
    // the real confusing stuff
    template <class component_type>
    pool<component_type>& pool_of() {
        static pool<component_type> the_pool;
        return the_pool;
    }

    template <class component_type>
    void add_component(entity entity_id, const component_type& value) {
        auto& items = pool_of<component_type>().items;
        if (entity_id >= items.size()) items.resize(entity_id + 1);
        items[entity_id] = value;
    }

    template <class component_type>
    component_type* try_get(entity entity_id) {
        auto& items = pool_of<component_type>().items;
        if (entity_id >= items.size() || !items[entity_id]) return nullptr;
        return &*items[entity_id];
    }

    template <class component_type>
    component_type& get(entity entity_id) {
        component_type* found = try_get<component_type>(entity_id);
        if (!found) {
            std::cerr << "entity \"" << names[entity_id] << "\" is missing a component\n";
            std::abort();
        }
        return *found;
    }

    model* load_model(const std::string& obj_path, const std::string& texture_path);
    // initilization related shenanigans
    void init();


    
    // render related
    bool is_render_running(); // a boolean for when the render is running its kinda obv
    void render(bool debug);  // the render func, the bool is for wireframes
    // window/context related
    void make_context_current();  // helper function to handle contexts/windows will be useless after adding queues
    void release_context();  // helper function to handle contexts/windows will be useless after adding queues
    // not done
    void cleanup();
    bool should_close();
}