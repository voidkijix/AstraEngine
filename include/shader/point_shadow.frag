#version 330 core
in vec3 worldPosition;
 
uniform vec3 lightPosition;
uniform float shadowRange;
 
void main()
{
    // store the distance to the light scaled into a 0 to 1 range
    gl_FragDepth = length(worldPosition - lightPosition) / shadowRange;
}