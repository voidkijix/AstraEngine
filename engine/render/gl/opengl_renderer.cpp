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
                "AstraEngine",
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

    void make_context_current() {
        SDL_GL_MakeCurrent(sdl_window, gl_context);
    }

    void release_context() {
        SDL_GL_MakeCurrent(nullptr, nullptr);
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
        const glm::mat4 projection = glm::perspective(eye.lens.fov,
            static_cast<float>(width) / static_cast<float>(height),
            eye.lens.near_plane, eye.lens.far_plane);

        glUseProgram(shaderProgram->ID);
        shaderProgram->setVec3("viewPos", eye.position);
        shaderProgram->setMat4("view", eye.view);
        shaderProgram->setMat4("projection", projection);

        // black unless there is a light
        // pain and suffering
        // never go past the shader array size
        const std::size_t point_count = std::min(queue.point_lights.size(), max_point_lights);
        glUniform1i(glGetUniformLocation(shaderProgram->ID, "pointLightCount"), static_cast<int>(point_count));
        for (std::size_t i = 0; i < point_count; i++) {
            const std::string slot = "[" + std::to_string(i) + "]";  // what on..
            shaderProgram->setVec3("pointLightPos" + slot, queue.point_lights[i].position);
            shaderProgram->setVec3("pointLightColor" + slot, queue.point_lights[i].color);
        }
        const std::size_t directional_count = std::min(queue.directional_lights.size(), max_directional_lights);
        glUniform1i(glGetUniformLocation(shaderProgram->ID, "directionalLightCount"), static_cast<int>(directional_count));
        for (std::size_t i = 0; i < directional_count; i++) {
            const std::string slot = "[" + std::to_string(i) + "]";
            shaderProgram->setVec3("directionalLightDir" + slot, queue.directional_lights[i].direction);
            shaderProgram->setVec3("directionalLightColor" + slot, queue.directional_lights[i].color);
        }
        std::vector<glm::mat4> matrices;
        std::size_t start = 0;

        // yes i know this is the most unreadable code ever
        // iam tired boss
        while (start < queue.commands.size()) {
            const model* current = queue.commands[start].shared;
            matrices.clear();
            
            while (start < queue.commands.size() && current == queue.commands[start].shared) {
                matrices.push_back(queue.commands[start].matrix);
                start++; // old habits die hard
            }

            // this is the point where you begin to relize that 90% of everything is trash, and that includes your code
            glBindBuffer(GL_ARRAY_BUFFER, current->instance_VBO); 
            glBufferData(GL_ARRAY_BUFFER, matrices.size() * sizeof(glm::mat4), matrices.data(), GL_DYNAMIC_DRAW); 

            // bind mesh-specific texture
            glActiveTexture(GL_TEXTURE0);
            glBindTexture(GL_TEXTURE_2D, current->texture_ID);
            glUniform1i(glGetUniformLocation(shaderProgram->ID, "texture_diffuse1"), 0);
            // bind mesh-specific VAO and finnaly draw
            glBindVertexArray(current->VAO);
            glDrawElementsInstanced(GL_TRIANGLES, static_cast<GLsizei>(current->index_count), GL_UNSIGNED_INT, 0, static_cast<GLsizei>(matrices.size()));
        }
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
        delete shaderProgram;
        shaderProgram = nullptr;
        SDL_GL_DestroyContext(gl_context);
        gl_context = nullptr;
    }
}