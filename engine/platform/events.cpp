#include <engine_states.h>

namespace astra {
    void poll_events() {
        SDL_Event event;
        while (SDL_PollEvent(&event)) {
            if (event.type == SDL_EVENT_QUIT) {
                is_running = false;
            }
        } 
        // simple deltatime
        static Uint64 last_time = 0;            // remembered between calls
        Uint64 current_time = SDL_GetTicksNS(); // nanoseconds
        if (last_time != 0) {
            delta_time = (current_time - last_time) / 1000000000.0f;
        }
        last_time = current_time;
    }
}