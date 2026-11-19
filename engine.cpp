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
#include <vector>
#include <unordered_map>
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
        std::cout << "OBJ error : " << std::endl;
        std::cout << "failed to load OBJ at " << obj_path << "\nterminating engine" << std::endl;
        std::cout << err << std::endl;
        return false;     
    }

    std::unordered_map<std::string, unsigned int> unique_vertices;

    for (const auto& shape : shapes) {
        for (const auto& index : shape.mesh.indices) {
            Vertex vertex{};

            // extract position
            vertex.Position = {
                attrib.vertices[3 * index.vertex_index + 0],
                attrib.vertices[3 * index.vertex_index + 1],
                attrib.vertices[3 * index.vertex_index + 2]
            };

            // extract normal if its there
            if (index.normal_index >= 0) {
                vertex.Normal = {
                    attrib.normals[3 * index.normal_index + 0],
                    attrib.normals[3 * index.normal_index + 1],
                    attrib.normals[3 * index.normal_index + 2]
                };
            }
            else {
                vertex.Normal = glm::vec3(0.0f,1.0f,0.0f);
            }
            // extracts the UV cords if its there
            if (index.texcoord_index >= 0) {
                vertex.TexCoords = {
                    attrib.texcoords[2 * index.texcoord_index + 0],
                    attrib.texcoords[2 * index.texcoord_index + 1]
                };
            }
            else {
                vertex.TexCoords = glm::vec2(0.0f,0.0f);
            }
            // hash key, for duplication
            std::string key = std::to_string(index.vertex_index) + "_" +
                std::to_string(index.normal_index >= 0 ? index.normal_index : -1) + "_" +
                std::to_string(index.texcoord_index >= 0 ? index.texcoord_index : -1);
            

            if (unique_vertices.count(key) == 0) {
                unique_vertices[key] = static_cast<unsigned int>(out_vertices.size());
                out_vertices.push_back(vertex);
            }
            out_indices.push_back(unique_vertices[key]);
        }
    }
    return true;
}

namespace astra {
    static std::unordered_map<std::string, model> models;
    static std::unordered_map<std::string, object> objects;

    void make_context_current() {
        SDL_GL_MakeCurrent(sdl_window, gl_context);
    }

    void release_context() {
        SDL_GL_MakeCurrent(nullptr, nullptr);
    }

    // get the object using its alias, obv
    object* get_object(const std::string& alias) {
        auto it = objects.find(alias); 
        if (it == objects.end()) return nullptr;
        return &it->second; 
    }

    // for editing obj data
    void rebuild_matrix(object& obj) {
        glm::mat4 model_matrix = glm::translate(glm::mat4(1.0f), obj.position);

        if (obj.rotation.x != 0.0f)
            model_matrix = glm::rotate(model_matrix, obj.rotation.x, glm::vec3(1.0f, 0.0f, 0.0f));
        if (obj.rotation.y != 0.0f)
            model_matrix = glm::rotate(model_matrix, obj.rotation.y, glm::vec3(0.0f, 1.0f, 0.0f));
        if (obj.rotation.z != 0.0f)
            model_matrix = glm::rotate(model_matrix, obj.rotation.z, glm::vec3(0.0f, 0.0f, 1.0f));

        model_matrix = glm::scale(model_matrix, obj.scale);
        obj.matrix = model_matrix;
    }
    // this is painfull, i hate bare implemntations
    mesh_editor& mesh_editor::rotate(const glm::vec3& delta_degrees) {
        if (!target) return *this;
        target->rotation += glm::radians(delta_degrees);   
        return *this;
    }

    mesh_editor& mesh_editor::set_rotation(const glm::vec3& new_degrees) {
        if (!target) return *this;
        target->rotation = glm::radians(new_degrees);
        return *this;
    }

    mesh_editor& mesh_editor::move(const glm::vec3& delta) {
        if (!target) return *this;
        target->position += delta;
        return *this;
    }

    mesh_editor& mesh_editor::set_position(const glm::vec3& new_position) {
        if (!target) return *this;
        target->position = new_position;
        return *this;
    }

    mesh_editor edit_obj(const std::string& alias) {
    object* found = get_object(alias);
    if (!found) {
        std::cout << "alias error : " << std::endl;
        std::cout << "no object found with alias \"" << alias << "\"" << std::endl;
    }
        return mesh_editor{ found };
    }

    // init ---------------------
    void init() {
        // buncha sdl stuff, aswell as telling openGL to cull faces for performance aswell as doing depth
        // debug
        if (!SDL_Init(SDL_INIT_VIDEO)) {
            std::cout << "SDL_Init failed: " << SDL_GetError() << std::endl;
            return;
        }
        // create window with OpenGL flags
        sdl_window = SDL_CreateWindow(
            "AstraEngine",
            1920, 1080,
            SDL_WINDOW_OPENGL | SDL_WINDOW_RESIZABLE
        );
        if (!sdl_window) {
            std::cout << "Window creation failed!" << std::endl;
            return;
        }
        // center window
        SDL_DisplayID display = SDL_GetPrimaryDisplay();
        SDL_Rect bounds;
        SDL_GetDisplayBounds(display, &bounds);
        int x = (bounds.w - 1920) / 2;
        int y = (bounds.h - 1080) / 2;
        SDL_SetWindowPosition(sdl_window, x, y);
        // create GL context with version hints
        SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3);
        SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 3);
        SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);
        SDL_GL_SetAttribute(SDL_GL_MULTISAMPLESAMPLES, 4);
        gl_context = SDL_GL_CreateContext(sdl_window);
        // debug
        if (!gl_context) {
            std::cout << "GL context creation failed: " << SDL_GetError() << std::endl;
            return;
        }
        SDL_GL_MakeCurrent(sdl_window, gl_context);
        SDL_GL_SetSwapInterval(1); // Vsync -- to be removed
        // hide cursor
        SDL_HideCursor();
        // load GL functions
        gladLoadGL(SDL_GL_GetProcAddress);
        glClearColor(0.2f,0.3f,0.3f,1.0f);
        glEnable(GL_CULL_FACE); 
        glEnable(GL_DEPTH_TEST); 
        glEnable(GL_MULTISAMPLE); 
        shaderProgram = new Shader("include/shader/shader.vert", "include/shader/shader.frag"); 
        SDL_GL_MakeCurrent(nullptr, nullptr);
        std::cout << "Engine Initilization Complete" << std::endl;
    }

    // obj add -----------------
    void obj_add(const std::string&filepath, const std::string& texturepath, const glm::vec3& position, const glm::vec3& rotation, const std::string& alias) {
        
        if (objects.count(alias)) {
            std::cout << "alias error : " << std::endl;
            std::cout << "alias \"" << alias << "\" already exists\nterminating engine" << std::endl;
            std::exit(EXIT_FAILURE);
        }


        auto it = models.find(filepath);
        if (it == models.end()) {
            model local_model;

            std::vector<Vertex> local_vertices;   // local vertex container
            std::vector<unsigned int> local_indices; // local indices container

        if (!load_obj(filepath, local_vertices, local_indices)) {
            std::cout << "OBJ error : " << std::endl;
            std::exit(EXIT_FAILURE);
        }

        local_model.index_count = static_cast<unsigned int>(local_indices.size());

        // AAAAAAAAAAAAAAAAAAAAAAA
        glGenVertexArrays(1, &local_model.VAO);
        glBindVertexArray(local_model.VAO);

        // iam so confused but ill try
        // empty tracking ID in VBO for a chunk of ghraphics memory
        glGenBuffers(1, &local_model.VBO);
        glBindBuffer(GL_ARRAY_BUFFER, local_model.VBO);

        // copy vectors into the VBO box and put it in vram
        glBufferData(GL_ARRAY_BUFFER, local_vertices.size() * sizeof(Vertex),
        local_vertices.data(), GL_STATIC_DRAW);

        // indicees, same steps
        glGenBuffers(1, &local_model.EBO);
        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, local_model.EBO);
        glBufferData(GL_ELEMENT_ARRAY_BUFFER, local_indices.size() * sizeof(unsigned int),
        local_indices.data(), GL_STATIC_DRAW);

        glBindBuffer(GL_ARRAY_BUFFER, local_model.VBO);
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
        glGenBuffers(1, &local_model.instance_VBO);
        glBindBuffer(GL_ARRAY_BUFFER, local_model.instance_VBO);
        glBufferData(GL_ARRAY_BUFFER, 0, nullptr, GL_DYNAMIC_DRAW);

        // a loop from location 1 to 4 setting up glVertexAttribPointer and calling glVertexAtrribDivisor
        std::size_t vec4Size = sizeof(glm::vec4);
        for (unsigned int i = 0; i < 4; i++) {
            glEnableVertexAttribArray(3 + i);
            glVertexAttribPointer(3 + i, 4, GL_FLOAT, GL_FALSE, sizeof(glm::mat4), (void*)(i * sizeof(glm::vec4)));
            glVertexAttribDivisor(3 + i, 1);
        }

        stbi_set_flip_vertically_on_load(true);
        glGenTextures(1, &local_model.texture_ID);
        glBindTexture(GL_TEXTURE_2D, local_model.texture_ID);

        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        int width, height, nrChannels;
        unsigned char* data = stbi_load(texturepath.c_str(), &width, &height, &nrChannels, 0);
        if (data) {
            GLenum format = (nrChannels == 4) ? GL_RGBA : GL_RGB;
            glTexImage2D(GL_TEXTURE_2D, 0, format, width, height, 0, format, GL_UNSIGNED_BYTE, data);
            glGenerateMipmap(GL_TEXTURE_2D);
        } else {
            std::cout << "texture error : " << std::endl;
            std::cout << "failed to load texture at " << texturepath << "\nterminating engine" << std::endl;
            std::exit(EXIT_FAILURE);
        }
        stbi_image_free(data);
        glBindVertexArray(0);
        it = models.emplace(filepath, std::move(local_model)).first;     // registered by file path, only after everything succeeded
        }
            object obj;
            obj.position = position;
            obj.rotation = glm::radians(rotation);
            obj.scale    = glm::vec3(1.0f);
            obj.parent   = &it->second;

            auto [obj_it, inserted] = objects.emplace(alias, obj);
            it->second.users.push_back(&obj_it->second);
        }

    // render func ----------
    static bool is_running = true;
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
        while(sdl_window != nullptr) { 
            SDL_Event event;
            while (SDL_PollEvent(&event)) {
                if (event.type == SDL_EVENT_QUIT) {
                    sdl_window = nullptr;
                }
                if (event.type == SDL_EVENT_WINDOW_RESIZED) {
                int width, height;
                SDL_GetWindowSize(sdl_window, &width, &height);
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
            for (auto& [path, m] : models) {
                if (m.users.empty()) continue;

                std::vector<glm::mat4> matrices;
                matrices.reserve(m.users.size());
                for (object* o : m.users) {
                    rebuild_matrix(*o);
                    matrices.push_back(o->matrix);
                }

                glBindBuffer(GL_ARRAY_BUFFER, m.instance_VBO); 
                glBufferData(GL_ARRAY_BUFFER, matrices.size() * sizeof(glm::mat4), matrices.data(), GL_DYNAMIC_DRAW); 

                // bind mesh-specific texture
                glActiveTexture(GL_TEXTURE0);
                glBindTexture(GL_TEXTURE_2D, m.texture_ID);
                glUniform1i(glGetUniformLocation(shaderProgram->ID, "texture_diffuse1"), 0);
                // bind mesh-specific VAO and finnaly draw
                glBindVertexArray(m.VAO);
                glDrawElementsInstanced(GL_TRIANGLES, static_cast<GLsizei>(m.index_count), GL_UNSIGNED_INT, 0, static_cast<GLsizei>(matrices.size()));
            }

            SDL_GL_SwapWindow(sdl_window);
        }
        std::cout << "Engine Render Stopped" << std::endl;
        SDL_GL_DestroyContext(gl_context);
        SDL_DestroyWindow(sdl_window);
        SDL_Quit();
        is_running = false;
        std::cout << "Engine Terminate" << std::endl;
    }
}