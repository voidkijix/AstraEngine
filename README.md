Copyright (C) 2026 [voidkijix]

This program is free software: you can redistribute it and/or modify
it under the terms of the GNU General Public License as published by
the Free Software Foundation, version 3 of the License.

> [!NOTE]
> This engine will have a vulkan rewrite in due time
  
This engine as we speak is simple and cannot do more beyond render a .obj and attach a jpg with some shaders and lighting  
Ill eventually add more to this engine in due time, but for now bear with this   
I hope that this engine will eventually be developed further into something more grand  
  
there are shaders by default, sadly you cant change them yet, but i will add that eventually  
ill also eventually add the capablity to edit the camera  

basic example of possible things
```cpp
astra::init();                          // initialize the engine
astra::make_context_current();          // claim OpenGL context
astra::obj_add(                         // add an object
    "path/to/model.obj", 
    "path/to/texture.jpg", 
    glm::vec3(0.0f, 0.0f, 0.0f),       // position
    glm::vec3(0.0f, 0.0f, 0.0f),       // rotation (degrees)
    "alias"
);
astra::release_context();               // release context
astra::render(false);                   // render
```
you can check main.cpp for how game logic could be implemented through threading  
i will eventually make it a queue instead rather than threading  
you could read astra.h in astralib within the include for a bit more info  
eventually more will be added  