// example script that is small
#include <astralib/astra.h>
#include <astralib/navis.h>
#include <chrono>
#include <thread>

void spin_left_and_right() {
    const float step = glm::radians(1.0f);

    while (astra::is_render_running()) {
        navis::get_entity("left").rotation.z  += step;
        navis::get_entity("right").rotation.z -= step;
        std::this_thread::sleep_for(std::chrono::milliseconds(16));
    }
}

// shrimple
int main() {
    astra::init();
    astra::make_context_current();

    astra::model* le_model = astra::load_model("temp/model.obj", "temp/texture.jpg");

    navis::spawn("left",   le_model, glm::vec3(-15.0f, -10.0f, -30.0f), glm::vec3(90.0f, 180.0f, 0.0f));
    navis::spawn("center", le_model, glm::vec3(  0.0f, -10.0f, -30.0f), glm::vec3(90.0f, 180.0f, 0.0f));
    navis::spawn("right",  le_model, glm::vec3( 15.0f, -10.0f, -30.0f), glm::vec3(90.0f, 180.0f, 0.0f));

    astra::release_context();

    std::thread render_thread([] { astra::render(false); });
    std::thread spin_thread(spin_left_and_right);
    render_thread.join();
    spin_thread.join();
}