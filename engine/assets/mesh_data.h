#pragma once
#include <string>
#include <vector>
#include <glm/glm.hpp>

struct Vertex { glm::vec3 Position; glm::vec3 Normal; glm::vec2 TexCoords; };

// for mesh_loading.cpp
bool load_obj(const std::string& obj_path, std::vector<Vertex>& out_vertices, std::vector<unsigned int>& out_indices);
void make_fallback_cube(std::vector<Vertex>& out_vertices, std::vector<unsigned int>& out_indices);