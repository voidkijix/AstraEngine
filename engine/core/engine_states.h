#pragma once
#include <atomic>
#include <memory>
#include <vector>
#include <glad/gl.h>
#include <SDL3/SDL.h>
#include <shader/shader.h>
#include <astralib/astra.h>

extern SDL_Window* sdl_window;
extern SDL_GLContext gl_context;
extern Shader* shaderProgram;

namespace astra {
    extern std::vector<std::unique_ptr<model>> all_models;
    extern std::atomic<bool> is_running;
}