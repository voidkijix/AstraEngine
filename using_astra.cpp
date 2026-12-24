// example script that is big
#include <astralib/astra.h>
#include <chrono>
#include <thread>

astra::entity add_model_entity(const std::string& name, astra::model* shared_model, float x_position) {
    astra::entity new_entity = astra::add_entity(name);

    astra::transform entity_transform;
    entity_transform.position = glm::vec3(x_position, -10.0f, -30.0f);
    entity_transform.rotation = glm::radians(glm::vec3(90.0f, 180.0f, 0.0f));
    //entity_transform.scale = glm::vec3(6.0f);

    astra::add_component(new_entity, entity_transform);
    astra::add_component(new_entity, astra::mesh_ref{shared_model});
    return new_entity;
}

void spin_left_and_right() {
    astra::entity left_entity  = astra::find_entity("left");
    astra::entity right_entity = astra::find_entity("right");

    const glm::vec3 degrees_per_tick = glm::radians(glm::vec3(0.0f, 0.0f, 1.0f));

    while (astra::is_render_running()) {
        astra::get<astra::transform>(left_entity).rotation  += degrees_per_tick;
        astra::get<astra::transform>(right_entity).rotation -= degrees_per_tick;
        std::this_thread::sleep_for(std::chrono::milliseconds(16));
    }
}

int main() {
    astra::init();
    astra::make_context_current();

    astra::model* le_model = astra::load_model("temp/fumo/model.obj", "temp/fumo/texture.jpg");

    add_model_entity("left",   le_model, -15.0f);
    add_model_entity("center", le_model,   0.0f);
    add_model_entity("right",  le_model,  15.0f);

    astra::release_context();

    std::thread spin_thread(spin_left_and_right);
    astra::render(false);
    spin_thread.join();
    astra::cleanup();
    return 0;
}