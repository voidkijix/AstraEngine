#pragma once
#include <astralib/astra.h>
#include <mesh_data.h>

namespace astra {
    // what every backend must be able to do in thoery
    struct renderer {
        virtual ~renderer() = default;   // safe deletion through this type hopefully
        virtual bool init(const init_settings& settings) = 0;
        virtual shader_id load_shader(const std::string& fragment_path, const std::string& vertex_path)  { return {}; }
        virtual void render_frame(const render_queue& queue) = 0;
        virtual void destroy() = 0;          // free GPU resources, supposdly
        // i think this one is obvious
        virtual void upload_model(model& target, const std::vector<Vertex>& vertices,
            const std::vector<unsigned int>& indices,
            const unsigned char* pixels, int width, int height,
            bool missing_texture) = 0;
    };
}