// genenuinly not doing this again
#pragma once
#include <renderer.h>
#include <memory>
#include <shader/shader.h>

namespace astra {
    struct opengl_renderer : renderer {
        bool init(const init_settings& settings) override;
        void upload_model(model& target, const std::vector<Vertex>& vertices,
                const std::vector<unsigned int>& indices,
                const unsigned char* pixels, int width, int height,
                bool missing_texture) override;
        void render_frame(const render_queue& queue) override;
        void destroy() override;
        shader_id load_shader(const std::string& fragment_path, const std::string& vertex_path) override;
        private:
        struct user_shader {
            std::string fragment_path;
            std::string vertex_path;
            std::unique_ptr<Shader> program;
        };
        std::vector<user_shader> user_shaders;  // shader_id.index - 1
        // directional light
        std::unique_ptr<Shader> directional_shadow_shader;
        unsigned int directional_shadow_fbo = 0;       // framebuffer to draw depth into
        unsigned int directional_shadow_maps = 0;      // texture array at one layer per light
        int directional_shadow_resolution_applied = 0; // last size that was built
        void create_directional_shadow_maps(int requested_size);
        int directional_shadow_size = 0;           // actual map size after clamping
        std::array<glm::mat4, max_directional_shadow_lights> directional_light_matrices{};
        std::array<int, max_directional_lights> directional_shadow_layers{};  // -1 means no shadow
        // point light
        std::unique_ptr<Shader> point_shadow_shader;
        unsigned int point_shadow_fbo = 0;
        std::array<unsigned int, max_point_shadow_lights> point_shadow_maps{};  // one cube each
        int point_shadow_resolution_applied = 0;
        int point_shadow_size = 0;
        void create_point_shadow_maps(int requested_size);
        void draw_batches(const render_queue& queue, bool color_pass, const glm::mat4& projection = glm::mat4(1.0f));
        const Shader& shader_for(shader_id id) const;
        void set_frame_uniforms(const Shader& program, const render_queue& queue, const glm::mat4& projection);
        void draw_directional_shadow_maps(const render_queue& queue);
        std::array<int, max_point_lights> point_shadow_layers{}; // -1 means no shadow like before
        void draw_point_shadow_maps(const render_queue& queue);
    };
}