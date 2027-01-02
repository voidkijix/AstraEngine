#define STB_IMAGE_IMPLEMENTATION
#include <stb_image/stb_image.h>
#include <cstddef>
#include <cstdint>
#include <iostream>
#include <engine_states.h>
#include <mesh_data.h>
#include <opengl_renderer.h>
#include <vulkan_renderer.h>

SDL_Window* sdl_window = nullptr;
SDL_GLContext gl_context = nullptr;
Shader* shaderProgram = nullptr;

namespace astra {
    std::vector<std::unique_ptr<model>> all_models;
    static std::unique_ptr<renderer> active_renderer;
    std::atomic<bool> is_running = true;  // variables hate me, threads love me

    bool init(const init_settings& settings) {
        std::cout << "Engine Initilization" << std::endl;
        is_running = true;
        // buncha sdl shenaigans, aswell as telling openGL to cull faces for performance aswell
        if (!SDL_Init(SDL_INIT_VIDEO)) {
            std::cout << "SDL_Init failed: " << SDL_GetError() << std::endl;
            cleanup();
            return false;
        }
        // the chosen one, this is to decide which renderer to use
        std::unique_ptr<renderer> chosen;
        if (settings.renderer == renderer_type::vulkan) chosen = std::make_unique<vulkan_renderer>();
        else chosen = std::make_unique<opengl_renderer>();

        if (!chosen->init(settings)) { chosen->destroy(); cleanup(); return false; }
        active_renderer = std::move(chosen);
        return true;

    }
    // public render that forwards to the backend (which hopefully is still clean)
    void render_frame(const render_queue& queue) { if (active_renderer) active_renderer->render_frame(queue); }
    shader_id load_shader(const std::string& fragment_path, const std::string& vertex_path) {
        if (!active_renderer) return {};
        return active_renderer->load_shader(fragment_path, vertex_path);
    }
    bool is_render_running() {
        return is_running;
    }
    // fallback texture
    constexpr unsigned char fallback_pixels[] = {
        255, 0, 255, 255,    0, 0, 0, 255,      // magenta, black
        0, 0, 0, 255,        255, 0, 255, 255   // black, magenta
    };
    constexpr int fallback_size = 2;

    model* load_model(const std::string& obj_path, const std::string& texture_path) {
            
        if (!active_renderer) {return nullptr;}
        for (const auto& existing : all_models) {
            // reuse only if both files match
            if (existing->path == obj_path && existing->texture_path == texture_path) {
            return existing.get();
            }
        }

        // not loaded? bummer, make a new one
        auto m = std::make_unique<model>();
        std::vector<Vertex> local_vertices;   // local vertex container
        std::vector<unsigned int> local_indices; // local indices container
        
        if (!load_obj(obj_path, local_vertices, local_indices)) {
            std::cout << "obj error at " << obj_path << " (using fallback)" << std::endl;
            make_fallback_cube(local_vertices, local_indices);
        }
    
        m->index_count = static_cast<unsigned int>(local_indices.size());
        // this is a little bit messy
        int width, height, nrChannels;
        stbi_set_flip_vertically_on_load(true);
        unsigned char* data = stbi_load(texture_path.c_str(), &width, &height, &nrChannels, 4); // needs to be 4 channels cus textures

        // so the engine doesnt crash from just one textrure
        const unsigned char* pixels = data;
        const bool missing_texture = (data == nullptr);
        if (missing_texture) {
            std::cout << "warning: could not load texture " << texture_path << " (using fallback)" << std::endl;
            pixels = fallback_pixels;
            width = height = fallback_size;
        }
        // send the mesh and texture to the GPU
        active_renderer->upload_model(*m, local_vertices, local_indices,
                                      pixels, width, height, missing_texture);
        stbi_image_free(data);
        // finish up
        m->path = obj_path;
        m->texture_path = texture_path;
        model* raw = m.get();            // grab the address before moving
        all_models.push_back(std::move(m));
        return raw;
    }

    void cleanup() {
        if (active_renderer) { active_renderer->destroy(); active_renderer.reset(); } // must happen before the window dies, in other words dont move it, i learnt this the hard way
        std::cout << "Engine Cleanup" << std::endl;
        all_models.clear();
        std::vector<std::string>().swap(names);
        for (pool_base* each_pool : all_pools) each_pool->reset();
        if (sdl_window) SDL_DestroyWindow(sdl_window);
        sdl_window = nullptr;
        std::cout << "Engine Terminated" << std::endl;
        SDL_Quit();
    }
}