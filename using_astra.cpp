// example script that is big but clean
#include <astralib/astra.h>

// a quick func simply for ease of use, can be done manually
astra::entity add_model_entity(const std::string& name, astra::model* shared_model, float x_position) {
    astra::entity new_entity = astra::add_entity(name);

    astra::transform entity_transform;
    entity_transform.position = glm::vec3(x_position, -10.0f, -40.0f);
    entity_transform.rotation = glm::radians(glm::vec3(90.0f, 180.0f, 0.0f));
    //entity_transform.scale = glm::vec3(6.0f);

    astra::add_component(new_entity, entity_transform);
    astra::add_component(new_entity, astra::mesh_ref{shared_model});
    return new_entity;
}


int main() {
    if (!astra::init()) return 1;
    //astra::render_config.wireframe = true;
    
    // just a single floor
    astra::model* floor_model = astra::load_model("no_floor.obj", "no_floor.png");
        const astra::entity ground = astra::add_entity("floor");
        astra::add_component(ground, astra::transform{
            glm::vec3(0.0f, -9.6f, -30.0f),
            glm::vec3(0.0f),
            glm::vec3(80.0f, 1.0f, 80.0f)});
        astra::add_component(ground, astra::mesh_ref{floor_model});
    // declare the entity and add components if you wish
    const astra::entity eye = astra::add_entity("camera");
    astra::add_component(eye, astra::transform{glm::vec3(0.0f,0.0f,10.0f)});
    astra::add_component(eye, astra::camera{});
    const astra::entity sunlight = astra::add_entity("sun");
    astra::add_component(sunlight, astra::transform{glm::vec3(0.0f), glm::radians(glm::vec3(-45.0f, 30.0f, 0.0f))});
    astra::add_component(sunlight, astra::directional_light{});
    
    // another option for light
    //const astra::entity lamp = astra::add_entity("light");
    //astra::add_component(lamp, astra::transform{glm::vec3(0.0f, 0.0f, 10.0f)});
    //astra::add_component(lamp, astra::point_light{})

    // declare a model for entities that use them
    astra::model* le_model = astra::load_model("temp/fumo/model.obj", "temp/fumo/texture.jpg");

    // uses the function at the top
    add_model_entity("left",   le_model, -15.0f);
    add_model_entity("center", le_model,   0.0f);
    add_model_entity("right",  le_model,  15.0f);

    // what you declare to edit the entity later on you can also directly call them if you must
    astra::entity left_entity  = astra::find_entity("left");
    astra::entity right_entity = astra::find_entity("right");

    // this is just so the lins are shorter
    const glm::vec3 degrees_per_second = glm::radians(glm::vec3(0.0f, 0.0f, 60.0f));
    const glm::vec3 sun_spin = glm::radians(glm::vec3(0.0f, 60.0f, 0.0f));

    astra::render_queue queue;  // reused every frame

    // the loop your logic will be mainly running here
    while (astra::is_render_running()) {
        astra::poll_events();
        astra::get<astra::transform>(left_entity).rotation  += degrees_per_second * astra::delta_time;
        astra::get<astra::transform>(right_entity).rotation -= degrees_per_second * astra::delta_time;
        //astra::get<astra::transform>(sunlight).rotation += sun_spin * astra::delta_time;
        astra::build_frame(queue);
        astra::render_frame(queue);
    }
    // cleans up the engine, reinitlization is possible after this aswell
    astra::cleanup();
    return 0;
}