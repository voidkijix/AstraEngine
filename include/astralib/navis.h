#pragma once
#include <astralib/astra.h>
#include <string>
#include <glm/glm.hpp>

// navis is bascicly an oversimplification and asbractions of astra.h since ECS tends to be overly unintuitive for newer devolpers
// also i can be lazy and dont wanna keep writing the amalgam of finger pain just to add a simple entity
namespace navis {

    // godotlike in a way
    // navis::get_entity("left").position.x += 1.0f
    inline astra::transform& get_entity(const std::string& name) {
        return astra::get<astra::transform>(astra::find_entity(name));
    }

    // makes an entity that draws a model
    // rotation is given in deg here and converted to rad
    inline astra::entity spawn(
        const std::string& name,
        astra::model* shared_model,
        const glm::vec3& position = glm::vec3(0.0f),
        const glm::vec3& rotation_degrees = glm::vec3(0.0f),
        const glm::vec3& scale = glm::vec3(1.0f)) {

        astra::entity new_entity = astra::add_entity(name);

        astra::transform start_transform;
        start_transform.position = position;
        start_transform.rotation = glm::radians(rotation_degrees);
        start_transform.scale    = scale;

        astra::add_component(new_entity, start_transform);
        astra::add_component(new_entity, astra::mesh_ref{shared_model});
        return new_entity;
    }
}