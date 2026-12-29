Copyright (C) 2026 [voidkijix]

This program is free software: you can redistribute it and/or modify
it under the terms of the GNU General Public License as published by
the Free Software Foundation, version 3 of the License.

> [!NOTE]
> This engine will have a vulkan option in due time  
> A rust repositry will also exist in due time  
  
This engine is simple though limited as we speak, but hopefully in the near future at some point it should be pretty decent to be used for real projects 
Ill eventually add more to this engine in due time, but for now bear with this  
I hope that this engine will eventually be developed further into something more grand  
  
there are shaders by default, sadly you cant change them yet, but i plan to make it changeable    
  
astra.h is the core api of this enginem  Interacting directly with the engine using an ECS system  
navis.h is the abstraction of astra.h made simply for ease of use  

basic example of possible things using astra and navis  
```cpp
#include <astralib/astra.h>
#include <astralib/navis.h>

int main() {
    astra::init();                          // initialize the engine

    astra::model* le_model = astra::load_model("model.obj", "texture.jpg"); // add a model and texture
    navis::spawn(                           // add the instance using the model
        "entity",                           // name of the instance
        le_model,                           // the model that was added as seen above
        glm::vec3(0.0f, 0.0f, -30.0f));     // the position of the instance

    navis::get_entity("entity").position.x += 1.0f;  // move it one unit to the right
    const float step = glm::radians(1.0f);

    // as an abtraction for light hasnt been added yet your going to have to use astra for this one
    const astra::entity lamp = astra::add_entity("light");
    astra::add_component(lamp, astra::transform{glm::vec3(0.0f, 0.0f, 10.0f)});
    astra::add_component(lamp, astra::point_light{})
    // --------

    astra::render_queue queue;

    while (astra::is_render_running()) {
        astra::poll_events(); // polling
        navis::get_entity("entity").rotation.z  += 1.0f * astra::delta_time;
        astra::build_frame(queue); // building
        astra::render_frame(queue); // rendering (uses whatever rendering you chose be it opengl or vulkan)
    }
    astra::cleanup();
    return 0;
}
```
you can check using_astra.cpp for how a more direct aproach with api using astra.h only and skipping navis.h, more complex projects could use this alongside navis for things navis cannot do, though using purley astra.h is fully possible  
in other words navis.h is optional as astra.h is the main api  
  
i will eventually implement queue instead of threading  
you could read astra.h and navis.h in astralib within the include for a bit more info  
  
hopefully within due time more features should exist  