#define STB_IMAGE_IMPLEMENTATION
#define TINYOBJLOADER_IMPLEMENTATION
#include <stb_image/stb_image.h>
#include <tinyobjloader/tiny_obj_loader.h>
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

static SDL_Window* sdl_window = nullptr;
static SDL_GLContext gl_context = nullptr;
static Shader* shaderProgram = nullptr;

// frame timing
static float lastFrame = 0.0f;
static float deltaTime = 0.0f;

// camera and transformations
static glm::vec3 cameraPos = glm::vec3(0.0f, 0.0f, 10.0f);
static glm::mat4 view = glm::mat4(1.0f);
static glm::mat4 projection = glm::perspective(glm::radians(45.0f), 1920.0f / 1080.0f, 0.1f, 100.0f);

struct Vertex {
    glm::vec3 Position;
    glm::vec3 Normal;
    glm::vec2 TexCoords;
};
struct corner_key {
    int vertex_index;
    int normal_index;     // -1 means none
    int texcoord_index;   // -1 means none
    std::size_t position;
};
// ordering for std::sort
bool key_less(const corner_key& left, const corner_key& right) {
    return std::tie(left.vertex_index, left.normal_index, left.texcoord_index)
         < std::tie(right.vertex_index, right.normal_index, right.texcoord_index);
}
std::vector<Vertex> vertices;
std::vector<unsigned int> indices;
bool load_obj(const std::string& obj_path, std::vector<Vertex>& out_vertices, std::vector<unsigned int>& out_indices) {
    tinyobj::attrib_t attrib;
    std::vector<tinyobj::shape_t> shapes;
    std::vector<tinyobj::material_t> material;
    
    out_vertices.clear();
    out_indices.clear();


    bool triangulate = true;
    std::string warn, err;
    if (!tinyobj::LoadObj(&attrib, &shapes, &material, &warn, &err, obj_path.c_str(), nullptr, triangulate)) {
        std::cout << "failed to load obj at " << obj_path << " (using fallback)" << std::endl;
        std::cout << err << std::endl;
        return false;     
    }
            // try to optimize like a good dev, feel like a bozo, figure it out, feel smart, relize it took 1h to do this :|
            // in the end a random guy in stackoverflow saved my sanity
            // this is so we dont use unordered_map anymore, this will be good for bigger models
            std::vector<corner_key> corners; 
            for (const auto& shape : shapes) {
                for (const auto& index : shape.mesh.indices) {
                    if (index.vertex_index < 0 || static_cast<std::size_t>(index.vertex_index) >= attrib.vertices.size() / 3) {
                        std::cout << "bad vertex index in " << obj_path << std::endl;
                        return false;
                    }  
                    if (index.normal_index >= 0 && static_cast<std::size_t>(index.normal_index) >= attrib.normals.size() / 3) {
                        std::cout << "bad normal index in " << obj_path << std::endl;
                        return false;
                    }
                    if (index.texcoord_index >= 0 && static_cast<std::size_t>(index.texcoord_index) >= attrib.texcoords.size() / 2) {
                        std::cout << "bad texcoord index in " << obj_path << std::endl;
                    return false;
                    }  
                    corners.push_back({index.vertex_index, index.normal_index,
                                    index.texcoord_index, corners.size()});
                }
            }
            // corners with the same three indices go next to each other
            std::sort(corners.begin(), corners.end(), key_less);

            // one slot per corner so it can be filled in any order
            out_indices.resize(corners.size());

            // one vertex per group of identical corners
            for (std::size_t i = 0; i < corners.size(); i++) {
                const corner_key& corner = corners[i];

                // checks if this combination hasnt had a vertex built for it yet
                const bool is_new = (i == 0) || key_less(corners[i - 1], corner);

                if (is_new) {
                    Vertex vertex{};

                    vertex.Position = {
                        attrib.vertices[3 * corner.vertex_index + 0],
                        attrib.vertices[3 * corner.vertex_index + 1],
                        attrib.vertices[3 * corner.vertex_index + 2]
                    };

                    if (corner.normal_index >= 0) {
                        vertex.Normal = {
                            attrib.normals[3 * corner.normal_index + 0],
                            attrib.normals[3 * corner.normal_index + 1],
                            attrib.normals[3 * corner.normal_index + 2]
                        };
                    } else {
                        vertex.Normal = glm::vec3(0.0f, 1.0f, 0.0f); // default points up
                    }

                    if (corner.texcoord_index >= 0) {
                        vertex.TexCoords = {
                            attrib.texcoords[2 * corner.texcoord_index + 0],
                            attrib.texcoords[2 * corner.texcoord_index + 1]
                        };
                    } else {
                        vertex.TexCoords = glm::vec2(0.0f, 0.0f);
                    }

                    out_vertices.push_back(vertex);
                }

                // runs for EVERY corner, point its original slot at the latest vertex
                out_indices[corner.position] = static_cast<unsigned int>(out_vertices.size() - 1);
            }
            return true;
}
// fallback shenanigens
void make_fallback_cube(std::vector<Vertex>& out_vertices, std::vector<unsigned int>& out_indices) {
    // load_obj may have half filled these before failing so this is neccecary
    out_vertices.clear();
    out_indices.clear();

    // this is just a cube, why manually write it? cus using a .obj isnt practical for fallback models, or it might be but i dont agree
    struct face_axes { glm::vec3 normal, right, up; };
    const face_axes faces[] = {
        {{ 1, 0, 0}, { 0, 0,-1}, {0, 1, 0}},
        {{-1, 0, 0}, { 0, 0, 1}, {0, 1, 0}},
        {{ 0, 1, 0}, { 1, 0, 0}, {0, 0,-1}},
        {{ 0,-1, 0}, { 1, 0, 0}, {0, 0, 1}},
        {{ 0, 0, 1}, { 1, 0, 0}, {0, 1, 0}},
        {{ 0, 0,-1}, {-1, 0, 0}, {0, 1, 0}},
    };

    for (const face_axes& face : faces) {
        const auto first = static_cast<unsigned int>(out_vertices.size());

        // corners in counte clockwise order from bottom left to bottom right to top right to top left
        const glm::vec2 corners[] = {{0, 0}, {1, 0}, {1, 1}, {0, 1}};
        for (const glm::vec2& corner : corners) {
            // this breaks 90% of the time i touch it, so whatever
            const glm::vec3 position = face.normal * 0.5f
                                     + face.right * (corner.x - 0.5f)
                                     + face.up * (corner.y - 0.5f);
            out_vertices.push_back({position, face.normal, corner});
        }

        // i hate this, its ugly
        for (unsigned int offset : {0u, 1u, 2u, 0u, 2u, 3u}) {
            out_indices.push_back(first + offset);
        }
    }
}

namespace astra {
    static std::vector<std::unique_ptr<model>> all_models;
    static std::atomic<bool> is_running = true; // variables hate me, threads love me

    void make_context_current() {
        SDL_GL_MakeCurrent(sdl_window, gl_context);
    }

    void release_context() {
        SDL_GL_MakeCurrent(nullptr, nullptr);
    }

    // for editing mesh data
    void rebuild_matrix(transform& t) {
        glm::mat4 model_matrix = glm::translate(glm::mat4(1.0f), t.position);

        if (t.rotation.x != 0.0f)
            model_matrix = glm::rotate(model_matrix, t.rotation.x, glm::vec3(1.0f, 0.0f, 0.0f));
        if (t.rotation.y != 0.0f)
            model_matrix = glm::rotate(model_matrix, t.rotation.y, glm::vec3(0.0f, 1.0f, 0.0f));
        if (t.rotation.z != 0.0f)
        model_matrix = glm::rotate(model_matrix, t.rotation.z, glm::vec3(0.0f, 0.0f, 1.0f));
    
    model_matrix = glm::scale(model_matrix, t.scale);
    t.matrix = model_matrix;
}

// init ---------------------
bool init() {
    std::cout << "Engine Initilization" << std::endl;
    is_running = true;
    // buncha sdl shenaigans, aswell as telling openGL to cull faces for performance aswell
        if (!SDL_Init(SDL_INIT_VIDEO)) {
            std::cout << "SDL_Init failed: " << SDL_GetError() << std::endl;
            cleanup();
            return false;
        }
        // set SDL openGL attributes before window creation not after, found that out a bit too late
        SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3);
        SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 3);
        SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);
        SDL_GL_SetAttribute(SDL_GL_MULTISAMPLEBUFFERS, 1);
        SDL_GL_SetAttribute(SDL_GL_MULTISAMPLESAMPLES, 4);
        // create window with OpenGL flags
        sdl_window = SDL_CreateWindow(
            "AstraEngine",
            1920, 1080,
            SDL_WINDOW_OPENGL | SDL_WINDOW_RESIZABLE
        );
        if (!sdl_window) {
            std::cout << "Window creation failed!" << std::endl;
            cleanup();
            return false;
        }
        // center window
        SDL_DisplayID display = SDL_GetPrimaryDisplay();
        SDL_Rect bounds;
        SDL_GetDisplayBounds(display, &bounds);
        int x = (bounds.w - 1920) / 2;
        int y = (bounds.h - 1080) / 2;
        SDL_SetWindowPosition(sdl_window, x, y);
        gl_context = SDL_GL_CreateContext(sdl_window);
        // used to be debug, but now its actually a feature
        if (!gl_context) {
            std::cout << "GL context creation failed: " << SDL_GetError() << std::endl;
            cleanup();
            return false;
        }
        SDL_GL_MakeCurrent(sdl_window, gl_context);
        SDL_GL_SetSwapInterval(1); // Vsync -- TODO: to be removed and make it optional
        // hide cursor
        SDL_HideCursor();
        // load GL functions and exit cleanly if it fails
        if (!gladLoadGL(SDL_GL_GetProcAddress)) {
            std::cout << "init: failed to load OpenGL functions" << std::endl;
            cleanup();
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
        // fallback textures
        constexpr unsigned char fallback_pixels[] = {
            255, 0, 255, 255,    0, 0, 0, 255,       // magenta, black
            0, 0, 0, 255,        255, 0, 255, 255    // black, magenta
        };
        constexpr int fallback_size = 2;
        model* load_model(const std::string& obj_path, const std::string& texture_path) {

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
        // AAAAAAAAAAAAAAAAAAAAAAA
        glGenVertexArrays(1, &m->VAO);
        glBindVertexArray(m->VAO);

        // iam so confused but ill try
        // empty tracking ID in VBO for a chunk of ghraphics memory
        glGenBuffers(1, &m->VBO);
        glBindBuffer(GL_ARRAY_BUFFER, m->VBO);

        // copy vectors into the VBO box and put it in vram
        glBufferData(GL_ARRAY_BUFFER, local_vertices.size() * sizeof(Vertex),
        local_vertices.data(), GL_STATIC_DRAW);

        // indicees, same steps
        glGenBuffers(1, &m->EBO);
        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, m->EBO);
        glBufferData(GL_ELEMENT_ARRAY_BUFFER, local_indices.size() * sizeof(unsigned int),
        local_indices.data(), GL_STATIC_DRAW);

        glBindBuffer(GL_ARRAY_BUFFER, m->VBO);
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
        glGenBuffers(1, &m->instance_VBO);
        glBindBuffer(GL_ARRAY_BUFFER, m->instance_VBO);
        glBufferData(GL_ARRAY_BUFFER, 0, nullptr, GL_DYNAMIC_DRAW);

        // a loop from location 1 to 4 setting up glVertexAttribPointer and calling glVertexAtrribDivisor
        for (unsigned int i = 0; i < 4; i++) {
            glEnableVertexAttribArray(3 + i);
            glVertexAttribPointer(3 + i, 4, GL_FLOAT, GL_FALSE, sizeof(glm::mat4), (void*)(i * sizeof(glm::vec4)));
            glVertexAttribDivisor(3 + i, 1);
        }

        glGenTextures(1, &m->texture_ID);
        glBindTexture(GL_TEXTURE_2D, m->texture_ID);

        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, missing_texture ? GL_NEAREST : GL_LINEAR_MIPMAP_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, missing_texture ? GL_NEAREST : GL_LINEAR);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, width, height, 0, GL_RGBA, GL_UNSIGNED_BYTE, pixels);
        glGenerateMipmap(GL_TEXTURE_2D);
        stbi_image_free(data);
        glBindVertexArray(0);

        // finish up
        m->path = obj_path;
        m->texture_path = texture_path;
        model* raw = m.get();            // grab the address before moving
        all_models.push_back(std::move(m));
        return raw;
    }

    // render func ----------
    bool is_render_running() {
        return is_running;
    }
    void render(bool debug) {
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
                    projection = glm::perspective(glm::radians(45.0f),
                    static_cast<float>(width) / static_cast<float>(height), 0.1f, 100.0f);
                }
                glViewport(0, 0, width, height);
                // recalculate projection if aspect ratio changed
                projection = glm::perspective(glm::radians(45.0f), (float)width / (float)height, 0.1f, 100.0f);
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
            glUniform3f(glGetUniformLocation(shaderProgram->ID, "lightColor"), 1.2f, 1.0f, 2.0f);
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

    // this for OpenGL
    static void destroy_opengl_gpu_resources() {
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
void cleanup() {
    destroy_opengl_gpu_resources(); // must happen before the window dies, in other words dont move it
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