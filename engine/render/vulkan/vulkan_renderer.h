// engine/render/vulkan/vulkan_renderer.h
#pragma once
#include <renderer.h>

namespace astra {
    struct vulkan_renderer : renderer {
        bool init(const init_settings& settings) override;
        void render(bool debug) override;
        void upload_model(model& target, const std::vector<Vertex>& vertices,
                    const std::vector<unsigned int>& indices,
                    const unsigned char* pixels, int width, int height,
                    bool missing_texture) override;
        void destroy() override;
    };
}