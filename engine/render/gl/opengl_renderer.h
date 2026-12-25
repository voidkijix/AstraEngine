// genenuinly not doing this again
#pragma once
#include <renderer.h>

namespace astra {
    struct opengl_renderer : renderer {
        bool init(const init_settings& settings) override;
        void upload_model(model& target, const std::vector<Vertex>& vertices,
                          const std::vector<unsigned int>& indices,
                          const unsigned char* pixels, int width, int height,
                          bool missing_texture) override;
        void render_frame(const render_queue& queue) override;
        void destroy() override;
    };
}