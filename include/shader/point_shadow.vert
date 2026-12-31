#version 330 core
layout (location = 0) in vec3 aPos;
layout (location = 3) in mat4 instanceModel;  // instance matrices, slots 3 to 6
 
uniform mat4 faceMatrix;  // projection * view of the cube face being drawn
 
out vec3 worldPosition;
 
void main()
{
    vec4 world = instanceModel * vec4(aPos, 1.0);
    worldPosition = world.xyz;
    gl_Position = faceMatrix * world;
}