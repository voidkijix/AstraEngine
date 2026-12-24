#define TINYOBJLOADER_IMPLEMENTATION
#include <mesh_data.h>
#include <tinyobjloader/tiny_obj_loader.h>
#include <algorithm>
#include <tuple>
#include <iostream>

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

        // corners in counter clockwise order from bottom left to bottom right to top right to top left
        const glm::vec2 corners[] = {{0, 0}, {1, 0}, {1, 1}, {0, 1}};
        for (const glm::vec2& corner : corners) {
            // this breaks 90% of the time i touch it, so whatever
            const glm::vec3 position = face.normal * 0.5f
                                     + face.right * (corner.x - 0.5f)
                                     + face.up * (corner.y - 0.5f);
            out_vertices.push_back({position, face.normal, corner});
        }

        // i dont hate this anymore, its not that ugly
        for (unsigned int offset : {0u, 1u, 2u, 0u, 2u, 3u}) {
            out_indices.push_back(first + offset);
        }
    }
}