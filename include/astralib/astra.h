#pragma once
#include <string>
#include <cstdint>
#include <vector>
#include <optional>  
#include <glm/glm.hpp>
#include <iostream>
#include <cstdlib>

namespace astra {

    enum class renderer_type { opengl, vulkan };
    struct init_settings {
        renderer_type renderer = renderer_type::opengl;
        bool vsync = true;
    };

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
        std::cout << "no entity named" << name << std::endl;
        std::abort();
    }

    // render options, lets hope i remember to add more
    struct render_settings {
        bool wireframe = false;
        bool vsync      = true;
        bool borderless = false;
        int window_width  = 1920;
        int window_height = 1080;
        bool shadows = true;
        int directional_shadow_resolution = 2048;  // shadow map width and height, higher = sharper
        int point_shadow_resolution = 1024;
        float directional_shadow_area = 100.0f;
    };
    inline render_settings render_config;
    // deltatime
    inline float delta_time = 0.0f; // seconds since the last frame, set by poll_events
    // input
    enum class key_code : std::uint8_t {
        a, b, c, d, e, f, g, h, i, j, k, l, m,
        n, o, p, q, r, s, t, u, v, w, x, y, z,
        num_0, num_1, num_2, num_3, num_4, num_5, num_6, num_7, num_8, num_9,
        up, down, left, right,
        space, enter, escape, tab, backspace,
        left_shift, right_shift, left_ctrl, right_ctrl, left_alt, right_alt,
        count  // not a key but used to size arrays
    };
    enum class mouse_button : std::uint8_t { left, right, middle, count };

    bool key_down(key_code code);      // held right now
    bool key_pressed(key_code code);   // went down this frame
    bool key_released(key_code code);  // went up this frame

    bool mouse_down(mouse_button button);
    bool mouse_pressed(mouse_button button);
    bool mouse_released(mouse_button button);

    glm::vec2 mouse_position();  // window coordinates
    glm::vec2 mouse_delta();     // movement this frame
    float mouse_scroll();        // wheel movement this frame
    void set_mouse_captured(bool captured);  // hides and locks the cursor

    void request_quit();  // makes is_render_running() return false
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
        std::string texture_path;
        std::string path;
    };

    struct shader_id { std::uint32_t index = 0; };  // 0 = the engine's default

    struct mesh_ref {
        model* shared = nullptr;
        shader_id shader{};
    };

    // depends on transform
    struct camera {
        float fov = glm::radians(45.0f);  // vertical and radians
        float near_plane = 0.1f;
        float far_plane = 100.0f;
    };
    struct point_light {  // a ball of light
        glm::vec3 color{1.0f};
        bool casts_shadows = true;
        float shadow_range = 100.0f; 
    };    
    struct directional_light { // name is obv
        glm::vec3 color{1.0f};
        bool casts_shadows = true;
    };

    // what the renderer gets for the frame
    struct frame_camera {
        glm::mat4 view{1.0f};
        glm::vec3 position{0.0f};
        camera lens;                      // fov, near, far (needs to be in this order, dont be a doofus)
    };
    struct frame_point_light {
        glm::vec3 position{0.0f};
        glm::vec3 color{1.0f};
        bool casts_shadows = true;
        float shadow_range = 100.0f; 
    };
    struct frame_directional_light {
        glm::vec3 direction{0.0f, 0.0f, -1.0f};  // the direction the light travels
        glm::vec3 color{1.0f};
        bool casts_shadows = true;
    };

    // the object needed to be drawn this frame
    struct draw_command {
        const model* shared = nullptr; // the model and texture
        glm::mat4 matrix{1.0f};        // where it is as of build_frame
        shader_id shader{};
    };
    inline constexpr std::size_t max_point_lights = 16;
    inline constexpr std::size_t max_directional_lights = 16;
    inline constexpr std::size_t max_directional_shadow_lights = 4;
    inline constexpr std::size_t max_point_shadow_lights = 4;
    // everything meant to be draw this frame, its reused so the memory is reused aswell
    struct render_queue {
        std::vector<draw_command> commands;
        std::optional<frame_camera> active_camera;  // empty means draw nothing
        std::vector<frame_point_light> point_lights;    // empty means the amalgam of darkness
        std::vector<frame_directional_light> directional_lights;    // empty means BURY THE LIGHT DEEP WITHIIIIN
    };
    // the real confusing stuff
    struct pool_base;
    inline std::vector<pool_base*> all_pools; // every pool that exists

    struct pool_base {
        pool_base() { all_pools.push_back(this); } // each pool lists itself when created
        virtual void reset() = 0;                  // each pool type knows how to empty itself
    };

    template <class component_type>
    struct pool : pool_base {
        std::vector<std::optional<component_type>> items;

        void reset() override {
            // destroy the components and free the memory
            std::vector<std::optional<component_type>>().swap(items);
        }
    };
    template <class component_type>
    pool<component_type>& pool_of() {
        static pool<component_type> the_pool; // constructed once thus so listed once
        return the_pool;
    }
    
    template <class component_type>
    void add_component(entity entity_id, const component_type& value) {
        if (entity_id >= names.size()) {
        std::cout << "add_component: invalid entity " << entity_id << std::endl;
        std::abort();
        }
        auto& items = pool_of<component_type>().items;
        if (entity_id >= items.size()) items.resize(entity_id + 1);
        items[entity_id] = value;
    }
    // try_get is a softer ver of get, some people asked about it so here
    template <class component_type>
    component_type* try_get(entity entity_id) {
        auto& items = pool_of<component_type>().items;
        if (entity_id >= items.size() || !items[entity_id]) return nullptr;
        return &*items[entity_id];
    }

    template <class component_type>
    component_type& get(entity entity_id) {
        component_type* found = try_get<component_type>(entity_id);
        if (found) return *found;

        if (entity_id >= names.size()) {
            std::cout << "get: invalid entity " << entity_id << std::endl;
        } 
        else {
            std::cout << "get: entity " << names[entity_id] << " is missing a component" << std::endl;
        }
    std::abort();
}

    model* load_model(const std::string& obj_path, const std::string& texture_path);
    // an empty path default to the existing shaders
    shader_id load_shader(const std::string& fragment_path, const std::string& vertex_path = {});
    // initilization related shenanigans
    bool init(const init_settings& settings = {});
    // render related
    bool is_render_running(); // a boolean for when the render is running its kinda obv
    // queue related
    void poll_events();  // handles window events in the main thread
    void build_frame(render_queue& queue);  // clears the queue then fills it from the ECS
    void render_frame(const render_queue& queue); // renders, i know..astonishing, it just draws the queue
    // window/context related
    void make_context_current();  // helper function to handle contexts/windows will be useless after adding queues
    void release_context();  // helper function to handle contexts/windows will be useless after adding queues
    // cleanup related
    void cleanup();
}