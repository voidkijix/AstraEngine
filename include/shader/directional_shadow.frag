#version 330 core
layout (location = 0) in vec3 aPos;
layout (location = 3) in mat4 instanceModel;  // instance matrices, slots 3 to 6
 
uniform mat4 directionalLightSpace;  // the light's projection * view
 
// it wasnt that devious after all
void main()
{
    gl_Position = directionalLightSpace * instanceModel * vec4(aPos, 1.0);
}