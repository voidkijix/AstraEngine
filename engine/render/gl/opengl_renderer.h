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
        std::unique_ptr<Shader> shadow_shader;
        unsigned int shadow_fbo = 0;       // framebuffer to draw depth into
        unsigned int shadow_maps = 0;      // texture array at one layer per light
        int shadow_resolution_applied = 0; // last size that was built
        void create_shadow_maps(int requested_size);
        int shadow_size = 0;           // actual map size after clamping
        std::array<glm::mat4, max_shadow_lights> light_matrices{};
        std::array<int, max_directional_lights> shadow_layers{};  // -1 means no shadow
        void draw_batches(const render_queue& queue, bool bind_textures);
        void draw_shadow_maps(const render_queue& queue);
    };
}