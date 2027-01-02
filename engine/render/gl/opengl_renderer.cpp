#include <engine_states.h>
#include <mesh_data.h>
#include <build_frame.h>
#include <iostream>
#include <string_view>
#include <cstdlib>
#include <glad/gl.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <SDL3/SDL.h>
#include <shader/shader.h>
#include <atomic>
#include <string>
#include <memory>
#include <vector>
#include <tuple>
#include <algorithm>
#include <astralib/astra.h>
#include <opengl_renderer.h>

namespace astra {

    bool opengl_renderer::init(const init_settings&) {
            // set SDL openGL attributes before window creation not after, found that out a bit too late
            SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3);
            SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 3);
            SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);
            SDL_GL_SetAttribute(SDL_GL_MULTISAMPLEBUFFERS, 1);
            SDL_GL_SetAttribute(SDL_GL_MULTISAMPLESAMPLES, 4);
            // create window with OpenGL flags
            sdl_window = SDL_CreateWindow(
                "VastrumEngine",
                render_config.window_width, render_config.window_height,
                SDL_WINDOW_OPENGL | SDL_WINDOW_RESIZABLE
            );
            if (!sdl_window) {
                std::cout << "Window creation failed!" << std::endl;
                return false;
            }
            // center window
            SDL_SetWindowPosition(sdl_window, SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED);  // TODO: old vars stay after cleanup, prob should be cleaned
            gl_context = SDL_GL_CreateContext(sdl_window);
            // used to be debug, but now its actually a feature
            if (!gl_context) {
                std::cout << "GL context creation failed: " << SDL_GetError() << std::endl;
                return false;
            }
            SDL_GL_MakeCurrent(sdl_window, gl_context);
            // hide cursor
            SDL_HideCursor();
            // load GL functions and exit cleanly if it fails
            if (!gladLoadGL(SDL_GL_GetProcAddress)) {
                std::cout << "init: failed to load OpenGL functions" << std::endl;
                return false;
            }
            glClearColor(0.03f, 0.03f, 0.03f, 1.0f);
            glEnable(GL_CULL_FACE); 
            glEnable(GL_DEPTH_TEST); 
            glEnable(GL_MULTISAMPLE); 
            shaderProgram = new Shader("include/shader/shader.vert", "include/shader/shader.frag"); 
            // loooong loooooong maaaaaaaaaaaaaan
            directional_shadow_shader = std::make_unique<Shader>( "include/shader/directional_shadow.vert", "include/shader/directional_shadow.frag");
            point_shadow_shader = std::make_unique<Shader>( "include/shader/point_shadow.vert", "include/shader/point_shadow.frag");
            // the engine should'nt draw without its own shaders
            if (!shaderProgram->is_valid() || !directional_shadow_shader->is_valid()
                || !point_shadow_shader->is_valid()) return false;
            return true;
        }
    // should get a reward for being the longest func ive ever seen
    void opengl_renderer::upload_model(model& target,
        const std::vector<Vertex>& vertices, const std::vector<unsigned int>& indices,
        const unsigned char* pixels, int width, int height, bool missing_texture) {
        // -- this is just a seperator so i can see --
        // AAAAAAAAAAAAAAAAAAAAAAA
        glGenVertexArrays(1, &target.VAO);
        glBindVertexArray(target.VAO);

        // iam so confused but ill try
        // empty tracking ID in VBO for a chunk of ghraphics memory
        glGenBuffers(1, &target.VBO);
        glBindBuffer(GL_ARRAY_BUFFER, target.VBO);

        // copy vectors into the VBO box and put it in vram
        glBufferData(GL_ARRAY_BUFFER, vertices.size() * sizeof(Vertex),
        vertices.data(), GL_STATIC_DRAW);

        // indicees, same steps
        glGenBuffers(1, &target.EBO);
        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, target.EBO);
        glBufferData(GL_ELEMENT_ARRAY_BUFFER, indices.size() * sizeof(unsigned int),
        indices.data(), GL_STATIC_DRAW);

        glBindBuffer(GL_ARRAY_BUFFER, target.VBO);
        glEnableVertexAttribArray(0);
        
        // position attribute
        glEnableVertexAttribArray(0);
        glVertexAttribPointer(0, 3, GL_FLOAT,GL_FALSE, sizeof(Vertex), (void*)(uintptr_t)offsetof(Vertex, Position));

        // normal attribute
        glEnableVertexAttribArray(1);
        glVertexAttribPointer(1, 3, GL_FLOAT,GL_FALSE, sizeof(Vertex), (void*)(uintptr_t)offsetof(Vertex, Normal));

        // UV texture attribute
        glEnableVertexAttribArray(2);
        glVertexAttribPointer(2, 2, GL_FLOAT,GL_FALSE, sizeof(Vertex), (void*)(uintptr_t)offsetof(Vertex, TexCoords));

        // setting up instance VBO
        glGenBuffers(1, &target.instance_VBO);
        glBindBuffer(GL_ARRAY_BUFFER, target.instance_VBO);
        glBufferData(GL_ARRAY_BUFFER, 0, nullptr, GL_DYNAMIC_DRAW);

        // a loop from location 1 to 4 setting up glVertexAttribPointer and calling glVertexAtrribDivisor
        for (unsigned int i = 0; i < 4; i++) {
            glEnableVertexAttribArray(3 + i);
            glVertexAttribPointer(3 + i, 4, GL_FLOAT, GL_FALSE, sizeof(glm::mat4), (void*)(i * sizeof(glm::vec4)));
            glVertexAttribDivisor(3 + i, 1);
        }

        glGenTextures(1, &target.texture_ID);
        glBindTexture(GL_TEXTURE_2D, target.texture_ID);

        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, missing_texture ? GL_NEAREST : GL_LINEAR_MIPMAP_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, missing_texture ? GL_NEAREST : GL_LINEAR);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, width, height, 0, GL_RGBA, GL_UNSIGNED_BYTE, pixels);
        glGenerateMipmap(GL_TEXTURE_2D);
        glBindVertexArray(0);
    }
    shader_id opengl_renderer::load_shader(const std::string& fragment_path,
                                           const std::string& vertex_path) {
        if (fragment_path.empty() & vertex_path.empty()) {return {};}
        for (std::size_t i = 0; i < user_shaders.size(); i++) {
            if (user_shaders[i].fragment_path == fragment_path && user_shaders[i].vertex_path == vertex_path) {
                return shader_id{static_cast<std::uint32_t>(i + 1)};
            }
        }
        // ternary operators are simple by design, but a pain to find once you get lost in your code
        const std::string fragment_file = fragment_path.empty()
            ? "include/shader/shader.frag"
            : fragment_path;    
        const std::string vertex_file = vertex_path.empty()
            ? "include/shader/shader.vert"
            : vertex_path;
        auto program = std::make_unique<Shader>(vertex_file.c_str(), fragment_file.c_str());
        if (!program->is_valid()) { return {}; }
        user_shaders.push_back({fragment_path, vertex_path, std::move(program)});

        return shader_id{static_cast<std::uint32_t>(user_shaders.size())};
    }

    const Shader& opengl_renderer::shader_for(shader_id id) const {
        if (id.index == 0 || id.index > user_shaders.size()) return *shaderProgram;
        return *user_shaders[id.index - 1].program;
    }

    void make_context_current() {
        SDL_GL_MakeCurrent(sdl_window, gl_context);
    }

    void release_context() {
        SDL_GL_MakeCurrent(nullptr, nullptr);
    }
    void opengl_renderer::create_directional_shadow_maps(int requested_size) {
        // delete the old ones, ofc you cant delete that which doesnt exist
        glDeleteTextures(1, &directional_shadow_maps);
        glDeleteFramebuffers(1, &directional_shadow_fbo);

        // keep the size within what the gpu allows
        int max_size = 0;
        glGetIntegerv(GL_MAX_TEXTURE_SIZE, &max_size);
        const int size = std::clamp(requested_size, 256, max_size);
        directional_shadow_size = size;

        // a stack of depth images, one per shadow light
        glGenTextures(1, &directional_shadow_maps);
        glBindTexture(GL_TEXTURE_2D_ARRAY, directional_shadow_maps);
        glTexImage3D(GL_TEXTURE_2D_ARRAY, 0, GL_DEPTH_COMPONENT24, size, size,
        static_cast<GLsizei>(max_directional_shadow_lights), 0, GL_DEPTH_COMPONENT, GL_FLOAT, nullptr);
        glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
        glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
        // anything outside the map counts as lit
        glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_BORDER);
        glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_BORDER);
        const float border[] = {1.0f, 1.0f, 1.0f, 1.0f};
        glTexParameterfv(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_BORDER_COLOR, border);

        // a framebuffer so it can draw into a texture instead of the window
        glGenFramebuffers(1, &directional_shadow_fbo);
        glBindFramebuffer(GL_FRAMEBUFFER, directional_shadow_fbo);
        glFramebufferTextureLayer(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, directional_shadow_maps, 0, 0);
        glDrawBuffer(GL_NONE);  // depth only, lacking of color
        glReadBuffer(GL_NONE);
        if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) {
            std::cout << "warning: shadow framebuffer is incomplete" << std::endl;
        }
        glBindFramebuffer(GL_FRAMEBUFFER, 0);  // back to the window once more
    }
    void opengl_renderer::create_point_shadow_maps(int requested_size) {
        // follows the same steps as create_directional_shadow_maps with slight diffrences
        glDeleteTextures(static_cast<GLsizei>(max_point_shadow_lights), point_shadow_maps.data());
        glDeleteFramebuffers(1, &point_shadow_fbo);

        int max_size = 0;
        glGetIntegerv(GL_MAX_CUBE_MAP_TEXTURE_SIZE, &max_size);
        point_shadow_size = std::clamp(requested_size, 256, max_size);

        glGenTextures(static_cast<GLsizei>(max_point_shadow_lights), point_shadow_maps.data());
        for (const unsigned int cube : point_shadow_maps) {
            glBindTexture(GL_TEXTURE_CUBE_MAP, cube);
            for (unsigned int face = 0; face < 6; face++) {
                glTexImage2D(GL_TEXTURE_CUBE_MAP_POSITIVE_X + face, 0, GL_DEPTH_COMPONENT24,
                    point_shadow_size, point_shadow_size, 0, GL_DEPTH_COMPONENT, GL_FLOAT, nullptr);
            }
            glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
            glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
            glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
            glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
            glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_R, GL_CLAMP_TO_EDGE);
        }

        glGenFramebuffers(1, &point_shadow_fbo);
        glBindFramebuffer(GL_FRAMEBUFFER, point_shadow_fbo);
        glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT,
            GL_TEXTURE_CUBE_MAP_POSITIVE_X, point_shadow_maps[0], 0);
        glDrawBuffer(GL_NONE);
        glReadBuffer(GL_NONE);
        if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) {
            std::cout << "warning: point shadow framebuffer is incomplete" << std::endl;
        }
        glBindFramebuffer(GL_FRAMEBUFFER, 0);
    }
    void opengl_renderer::draw_batches(const render_queue& queue, bool color_pass, const glm::mat4& projection) {
        const Shader* bound = nullptr;
        std::vector<glm::mat4> matrices;
        std::size_t start = 0;

        // yes i know this is the most unreadable code ever
        // iam tired boss
        while (start < queue.commands.size()) {
            const model* current = queue.commands[start].shared;
            const shader_id current_shader = queue.commands[start].shader; 
            matrices.clear();
            
            while (start < queue.commands.size() && current == queue.commands[start].shared
                && current_shader.index == queue.commands[start].shader.index) {
                matrices.push_back(queue.commands[start].matrix);
                start++; // old habits die hard
            }

            // this is the point where you begin to relize that 90% of everything is trash, and that includes your code
            glBindBuffer(GL_ARRAY_BUFFER, current->instance_VBO); 
            glBufferData(GL_ARRAY_BUFFER, matrices.size() * sizeof(glm::mat4), matrices.data(), GL_DYNAMIC_DRAW); 

            // bind mesh-specific texture
            if (color_pass) {
                const Shader& program = shader_for(current_shader);
                if (&program != bound) {
                    set_frame_uniforms(program, queue, projection);
                    bound = &program;
                }
                glActiveTexture(GL_TEXTURE0);
                glBindTexture(GL_TEXTURE_2D, current->texture_ID);
            }
            // bind mesh-specific VAO and finnaly draw
            glBindVertexArray(current->VAO);
            glDrawElementsInstanced(GL_TRIANGLES, static_cast<GLsizei>(current->index_count), GL_UNSIGNED_INT, 0, static_cast<GLsizei>(matrices.size()));
        }
    }
    void opengl_renderer::draw_directional_shadow_maps(const render_queue& queue) {
        directional_shadow_layers.fill(-1);
        if (!render_config.shadows || !queue.active_camera) return;

        // a box in front of the camera
        const float area = std::max(render_config.directional_shadow_area, 1.0f);
        const float half = area * 0.5f;
        const glm::vec3 forward = -glm::vec3(glm::inverse(queue.active_camera->view)[2]);
        const glm::vec3 center = queue.active_camera->position + forward * half;

        glUseProgram(directional_shadow_shader->ID);
        glBindFramebuffer(GL_FRAMEBUFFER, directional_shadow_fbo);
        glViewport(0, 0, directional_shadow_size, directional_shadow_size);
        glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);  // no wireframe shadows
        glEnable(GL_POLYGON_OFFSET_FILL);           // stops surfaces shadowing themselves
        glPolygonOffset(2.0f, 4.0f);

        std::size_t layer = 0;
        const std::size_t count = std::min(queue.directional_lights.size(), max_directional_lights);
        for (std::size_t i = 0; i < count && layer < max_directional_shadow_lights; i++) {
            const frame_directional_light& sun = queue.directional_lights[i];
            if (!sun.casts_shadows) continue;

            // lookAt breaks if the "up" lines up with the light, ironic
            const glm::vec3 up = std::abs(sun.direction.y) > 0.99f
                ? glm::vec3(0.0f, 0.0f, 1.0f) : glm::vec3(0.0f, 1.0f, 0.0f);
            directional_light_matrices[layer] =
                glm::ortho(-half, half, -half, half, 0.0f, area * 2.0f)
                * glm::lookAt(center - sun.direction * area, center, up);

            // opengl eventually turns into, copy paste your own code, change variables, done
            glFramebufferTextureLayer(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT,
                directional_shadow_maps, 0, static_cast<GLint>(layer));
            glClear(GL_DEPTH_BUFFER_BIT);  // wipe last frame's depth
            directional_shadow_shader->setMat4("directionalLightSpace", directional_light_matrices[layer]);
            draw_batches(queue, false);

            directional_shadow_layers[i] = static_cast<int>(layer);
            layer++;
        }

        // put things back
        glDisable(GL_POLYGON_OFFSET_FILL);
        glBindFramebuffer(GL_FRAMEBUFFER, 0);
        if (render_config.wireframe) glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);
    }
    void opengl_renderer::draw_point_shadow_maps(const render_queue& queue) {
        point_shadow_layers.fill(-1);
        if (!render_config.shadows || !queue.active_camera) return;

        // where each cube face looks and which way is up for it (+X -X +Y -Y +Z -Z)
        static const glm::vec3 directions[6] = {
            {1, 0, 0}, {-1, 0, 0}, {0, 1, 0}, {0, -1, 0}, {0, 0, 1}, {0, 0, -1}};
        static const glm::vec3 ups[6] = {
            {0, -1, 0}, {0, -1, 0}, {0, 0, 1}, {0, 0, -1}, {0, -1, 0}, {0, -1, 0}};

        glUseProgram(point_shadow_shader->ID);
        glBindFramebuffer(GL_FRAMEBUFFER, point_shadow_fbo);
        glViewport(0, 0, point_shadow_size, point_shadow_size);
        glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);

        std::size_t cube = 0;
        const std::size_t count = std::min(queue.point_lights.size(), max_point_lights);
        for (std::size_t i = 0; i < count && cube < max_point_shadow_lights; i++) {
            const frame_point_light& bulb = queue.point_lights[i];
            if (!bulb.casts_shadows || bulb.shadow_range <= 0.1f) continue;

            // 90 degrees and square thus six faces cover every direction
            const glm::mat4 face_projection =
                glm::perspective(glm::radians(90.0f), 1.0f, 0.1f, bulb.shadow_range);
            point_shadow_shader->setVec3("lightPosition", bulb.position);
            glUniform1f(glGetUniformLocation(point_shadow_shader->ID, "shadowRange"), bulb.shadow_range);

            for (unsigned int face = 0; face < 6; face++) {
                glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT,
                    GL_TEXTURE_CUBE_MAP_POSITIVE_X + face, point_shadow_maps[cube], 0);
                glClear(GL_DEPTH_BUFFER_BIT);
                point_shadow_shader->setMat4("faceMatrix", face_projection
                    * glm::lookAt(bulb.position, bulb.position + directions[face], ups[face]));
                draw_batches(queue, false);
            }
            point_shadow_layers[i] = static_cast<int>(cube);
            cube++;
        }

        glBindFramebuffer(GL_FRAMEBUFFER, 0);
        if (render_config.wireframe) glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);
    }
    void opengl_renderer::set_frame_uniforms(const Shader& program, const render_queue& queue,
                                             const glm::mat4& projection) {
        
        glUseProgram(program.ID);
        program.setVec3("viewPos", queue.active_camera->position);
        program.setMat4("view", queue.active_camera->view);
        program.setMat4("projection", projection);
        // shadow maps go on texture unit 1 and the model texture stays on 0
        // this got big quick
        glActiveTexture(GL_TEXTURE1);
        glBindTexture(GL_TEXTURE_2D_ARRAY, directional_shadow_maps);
        glUniform1i(glGetUniformLocation(program.ID, "directionalShadowMaps"), 1);
        for (std::size_t i = 0; i < max_directional_shadow_lights; i++) {
            program.setMat4("directionalLightSpace[" + std::to_string(i) + "]",
                directional_light_matrices[i]);
        }
        for (std::size_t i = 0; i < max_point_shadow_lights; i++) {
            const int unit = 2 + static_cast<int>(i);
            glActiveTexture(GL_TEXTURE0 + unit);
            glBindTexture(GL_TEXTURE_CUBE_MAP, point_shadow_maps[i]);
            const std::string name = "pointShadowMaps[" + std::to_string(i) + "]";
            glUniform1i(glGetUniformLocation(program.ID, name.c_str()), unit);
        }
        // black unless there is a light
        // pain and suffering
        // never go past the shader array size, supposdly
        const std::size_t point_count = std::min(queue.point_lights.size(), max_point_lights);
        glUniform1i(glGetUniformLocation(program.ID, "pointLightCount"), static_cast<int>(point_count));
        for (std::size_t i = 0; i < point_count; i++) {
            const std::string slot = "[" + std::to_string(i) + "]";  // what on..
            program.setVec3("pointLightPos" + slot, queue.point_lights[i].position);
            program.setVec3("pointLightColor" + slot, queue.point_lights[i].color);
            // AAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAA
            glUniform1i(glGetUniformLocation(program.ID, ("pointShadowLayer" + slot).c_str()), point_shadow_layers[i]);
            glUniform1f(glGetUniformLocation(program.ID, ("pointShadowRange" + slot).c_str()), queue.point_lights[i].shadow_range);
        }
        const std::size_t directional_count = std::min(queue.directional_lights.size(), max_directional_lights);
        glUniform1i(glGetUniformLocation(program.ID, "directionalLightCount"), static_cast<int>(directional_count));
        for (std::size_t i = 0; i < directional_count; i++) {
            const std::string slot = "[" + std::to_string(i) + "]";
            program.setVec3("directionalLightDir" + slot, queue.directional_lights[i].direction);
            program.setVec3("directionalLightColor" + slot, queue.directional_lights[i].color);
            glUniform1i(glGetUniformLocation(program.ID, ("directionalShadowLayer" + slot).c_str()), directional_shadow_layers[i]);
        }
        glUniform1i(glGetUniformLocation(program.ID, "texture_diffuse1"), 0);
    }
    void opengl_renderer::render_frame(const render_queue& queue) {
        int width = 0, height = 0;
        SDL_GetWindowSizeInPixels(sdl_window, &width, &height);
        // for if the user minimizes, i sadly cant test this as i use niri -- TODO: get someone to test this
        if (width > 0 && height > 0) {
            glViewport(0, 0, width, height);
        }
        // wireframe
        if (render_config.wireframe) {glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);}
        else { glPolygonMode(GL_FRONT_AND_BACK, GL_FILL); }
        // vsync
        static int applied_vsync = -1;
        if (int(render_config.vsync) != applied_vsync) { 
            SDL_GL_SetSwapInterval(int(render_config.vsync));
            applied_vsync = render_config.vsync;
        }
        // shadows, it builds on first use and only rebuilds if the setting changes, optimization peam
        if (render_config.shadows && render_config.directional_shadow_resolution != directional_shadow_resolution_applied) {
            create_directional_shadow_maps(render_config.directional_shadow_resolution);
            directional_shadow_resolution_applied = render_config.directional_shadow_resolution;
        }
        if (render_config.shadows && render_config.point_shadow_resolution != point_shadow_resolution_applied) {
            create_point_shadow_maps(render_config.point_shadow_resolution);
            point_shadow_resolution_applied = render_config.point_shadow_resolution;
        }
        // borders
        static int applied_borderless = -1;
        if (render_config.borderless != applied_borderless) { 
            SDL_SetWindowBordered(sdl_window, !render_config.borderless);
            applied_borderless = render_config.borderless;
        }
        static int applied_width = -1;
        static int applied_height = -1;
        const int wanted_width = render_config.window_width;
        const int wanted_height = render_config.window_height;

        if (wanted_width > 0 && wanted_height > 0 && (wanted_width != applied_width || wanted_height != applied_height)) { // should ignore odd sizes
            SDL_SetWindowSize(sdl_window, wanted_width, wanted_height);
            applied_width = wanted_width;
            applied_height = wanted_height;
        }

        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        // if nothing to look through or its minimized the screen is shown as clear (hopefully)
        if (!queue.active_camera || width <= 0 || height <= 0) {
            SDL_GL_SwapWindow(sdl_window);
            return;
        }
        const frame_camera& eye = *queue.active_camera;
        const glm::mat4 projection = glm::perspective(queue.active_camera->lens.fov,
            static_cast<float>(width) / static_cast<float>(height),
            queue.active_camera->lens.near_plane, queue.active_camera->lens.far_plane);

        draw_directional_shadow_maps(queue);
        draw_point_shadow_maps(queue); 
        glViewport(0, 0, width, height);
        draw_batches(queue, true, projection);
        SDL_GL_SwapWindow(sdl_window);
    }
    // you see the data in this picture, i would like them gone. said the mafia boss
    // it cleans up all the opengl resources
    void opengl_renderer::destroy() {
        if (!gl_context) return;
        SDL_GL_MakeCurrent(sdl_window, gl_context);
        std::cout << "OpenGL Cleanup" << std::endl;
            for (const auto& loaded : all_models) {
                glDeleteVertexArrays(1, &loaded->VAO);
                glDeleteBuffers(1, &loaded->VBO);
                glDeleteBuffers(1, &loaded->EBO);
                glDeleteBuffers(1, &loaded->instance_VBO);
                glDeleteTextures(1, &loaded->texture_ID);
            }
        glDeleteFramebuffers(1, &directional_shadow_fbo);
        glDeleteFramebuffers(1, &point_shadow_fbo);
        glDeleteTextures(1, &directional_shadow_maps);
        glDeleteTextures(static_cast<GLsizei>(max_point_shadow_lights), point_shadow_maps.data());
        directional_shadow_fbo = 0;
        directional_shadow_maps = 0;
        point_shadow_fbo = 0;
        point_shadow_maps.fill(0);  // pain
        directional_shadow_resolution_applied = 0;
        point_shadow_resolution_applied = 0;
        user_shaders.clear();
        delete shaderProgram;
        shaderProgram = nullptr;
        directional_shadow_shader.reset();
        point_shadow_shader.reset();
        SDL_GL_DestroyContext(gl_context);
        gl_context = nullptr;
    }
}