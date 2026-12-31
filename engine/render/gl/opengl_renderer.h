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
        private:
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
        void draw_batches(const render_queue& queue, bool bind_textures);
        void draw_directional_shadow_maps(const render_queue& queue);
        std::array<int, max_point_lights> point_shadow_layers{}; // -1 means no shadow like before
        void draw_point_shadow_maps(const render_queue& queue);
    };
}