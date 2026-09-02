//example script
#include <astralib/astra.h>
#include <iostream>
#include <thread>
#include <GLFW/glfw3.h>

void funnyrotate() {
    while (astra::is_render_running()) {
        astra::edit_obj("thing").rotate(glm::vec3(0.0f, 0.0f, 1.0f));
        std::this_thread::sleep_for(std::chrono::milliseconds(16));
    }
}

int main() {
    astra::init();
    astra::make_context_current();
    astra::obj_add("temp/model.obj", "temp/texture.jpg", glm::vec3(0.0f, -10.0f, -30.0f), glm::vec3(90.0f, 180.0f, 0.0f), "thing");
    astra::release_context();
    
    std::thread renderThread([]{ astra::render(false); });
    std::thread funny(funnyrotate);
    
    renderThread.join();
    funny.join();
    return 0;
}