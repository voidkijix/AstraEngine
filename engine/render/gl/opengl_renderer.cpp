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
#include <memory>
#include <vector>
#include <tuple>
#include <algorithm>
#include <astralib/astra.h>
#include <opengl_renderer.h>

// frame timing
static float lastFrame = 0.0f;
static float deltaTime = 0.0f;

// camera and transformations -- TODO: camera should be a component
static glm::vec3 cameraPos = glm::vec3(0.0f, 0.0f, 10.0f);
static glm::mat4 view = glm::mat4(1.0f);
static glm::mat4 projection = glm::perspective(glm::radians(45.0f), 1920.0f / 1080.0f, 0.1f, 100.0f);

namespace astra {

    bool opengl_renderer::init(const init_settings&) { 
            // set SDL openGL attributes before window creation not after, found that out a bit too late
            SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3);
            SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 3);
            SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);
            SDL_GL_SetAttribute(SDL_GL_MULTISAMPLEBUFFERS, 1);
            SDL_GL_SetAttribute(SDL_GL_MULTISAMPLESAMPLES, 4);
            // create window with OpenGL flags
            sdl_window = SDL_CreateWindow(  // TODO: Prob make this customizable
                "AstraEngine",
                1920, 1080,
                SDL_WINDOW_OPENGL | SDL_WINDOW_RESIZABLE
            );
            if (!sdl_window) {
                std::cout << "Window creation failed!" << std::endl;
                return false;
            }
            // center window
            SDL_DisplayID display = SDL_GetPrimaryDisplay();
            SDL_Rect bounds;
            SDL_GetDisplayBounds(display, &bounds);
            int x = (bounds.w - 1920) / 2;  // TODO: shouldnt be hardcoded
            int y = (bounds.h - 1080) / 2;  
            SDL_SetWindowPosition(sdl_window, x, y);
            gl_context = SDL_GL_CreateContext(sdl_window);
            // used to be debug, but now its actually a feature
            if (!gl_context) {
                std::cout << "GL context creation failed: " << SDL_GetError() << std::endl;
                return false;
            }
            SDL_GL_MakeCurrent(sdl_window, gl_context);
            SDL_GL_SetSwapInterval(1); // Vsync -- TODO: to be removed and make it optional rather than hardcoded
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
            SDL_GL_MakeCurrent(nullptr, nullptr);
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

    // render func ----------
    void opengl_renderer::render(bool debug) {
    SDL_GL_MakeCurrent(sdl_window, gl_context);  // claim context on this thread
    if (debug == true) {
        glPolygonMode(GL_FRONT_AND_BACK,GL_LINE);
    }

    std::cout << "Engine Render Started" << std::endl;
        // render loop 
        while (is_running) { 
            SDL_Event event;
            while (SDL_PollEvent(&event)) {
                if (event.type == SDL_EVENT_QUIT) {
                    is_running = false;
                }
                if (event.type == SDL_EVENT_WINDOW_RESIZED) {
                int width, height;
                SDL_GetWindowSize(sdl_window, &width, &height);
                // for if the user minimizes, i sadly cant test this as i use niri -- TODO: get someone to test this
                if (width > 0 && height > 0) {
                    glViewport(0, 0, width, height);
                    // recalculate projection if aspect ratio changed
                    projection = glm::perspective(glm::radians(45.0f),
                    static_cast<float>(width) / static_cast<float>(height), 0.1f, 100.0f);
                }
                }
            }
            // standard deltatime
            float currentFrame = (float)SDL_GetTicks() / 1000.0f;
            float deltaTime = currentFrame - lastFrame;
            lastFrame = currentFrame;
            glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
            view = glm::lookAt(cameraPos,glm::vec3(0.0f, 0.0f, 0.0f),glm::vec3(0.0f, 1.0f, 0.0f));
            // sending the matrices to shader program's input slots, please save me
            glUseProgram(shaderProgram->ID);
            glUniform3f(glGetUniformLocation(shaderProgram->ID, "lightPos"), 0.0f, 5.0f, 5.0f);
            glUniform3f(glGetUniformLocation(shaderProgram->ID, "viewPos"), cameraPos.x, cameraPos.y, cameraPos.z);
            glUniform3f(glGetUniformLocation(shaderProgram->ID, "lightColor"), 1.0f, 1.0f, 1.0f);
            glUniform3f(glGetUniformLocation(shaderProgram->ID, "objectColor"), 1.0f, 0.5f, 0.31f);

            glUniformMatrix4fv(glGetUniformLocation(shaderProgram->ID, "view"), 1, GL_FALSE, glm::value_ptr(view)); 
            glUniformMatrix4fv(glGetUniformLocation(shaderProgram->ID, "projection"), 1, GL_FALSE, glm::value_ptr(projection));
            
            // this is the point where you begin to relize that 90% of everything is trash, and that includes your code
            for (const auto& m : all_models) {
                std::vector<glm::mat4> matrices;

                // yes i know this is the most unreadable loop ever
                // iam tired boss
                for (entity e = 0; e < names.size(); e++) {

                    auto* ref = try_get<mesh_ref>(e);
                    auto* t   = try_get<transform>(e);

                    if (ref && t && ref->shared == m.get()) {
                        rebuild_matrix(*t);
                        matrices.push_back(t->matrix);
                    }
                }


                if (matrices.empty()) continue;

                glBindBuffer(GL_ARRAY_BUFFER, m->instance_VBO); 
                glBufferData(GL_ARRAY_BUFFER, matrices.size() * sizeof(glm::mat4), matrices.data(), GL_DYNAMIC_DRAW); 

                // bind mesh-specific texture
                glActiveTexture(GL_TEXTURE0);
                glBindTexture(GL_TEXTURE_2D, m->texture_ID);
                glUniform1i(glGetUniformLocation(shaderProgram->ID, "texture_diffuse1"), 0);
                // bind mesh-specific VAO and finnaly draw
                glBindVertexArray(m->VAO);
                glDrawElementsInstanced(GL_TRIANGLES, static_cast<GLsizei>(m->index_count), GL_UNSIGNED_INT, 0, static_cast<GLsizei>(matrices.size()));
            }

            SDL_GL_SwapWindow(sdl_window);
        }
        std::cout << "Engine Render Stopped" << std::endl;
        is_running = false;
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