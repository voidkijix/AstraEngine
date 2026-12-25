// this is a stub, i didnt make this yet, its just a placeholder
#include <vulkan_renderer.h>
#include <cstdlib>
#include <iostream>

namespace astra {
    bool vulkan_renderer::init(const init_settings&) {
        std::cout << "warning: vulkan is not supported yet" << std::endl;
        cleanup();
        std::exit(EXIT_FAILURE); // never returns, so no return value is needed
    }
    // you though you'd see a real func, but it was me, STUB!!
    // i know these jokes are corny, try coding at 3am and tell me if you make better ones
    // not to mention oddly enough these dumb comments help me remember where everything is
    // knowing at some point someone mgith contribute to this repo, goodluck, i myself dont remember a large portion of this code
    // ofc if you add comments that are actually helpfull unlike mine that too would be great, iam relativly new to big projects
    // if not for stackoverflow, youtube tutorials, opengl docs i probably wouldnt have made it this far
    // this gives me hope that at some point in the future, vibecoding wont be a standard
    // ofcourse if you want to write the vulkan renderer yourself your welcome to, but dont expect a garunteed merge as i want to implement my own optimizations
    // bogos binted
    void vulkan_renderer::upload_model(model& target,
        const std::vector<Vertex>& vertices, const std::vector<unsigned int>& indices,
        const unsigned char* pixels, int width, int height, bool missing_texture) {}
    void vulkan_renderer::render_frame(const render_queue&) {} // stub, nothing to draw yet
    void vulkan_renderer::destroy() {}    // nothing to free, everything is free, FREEEEE
}