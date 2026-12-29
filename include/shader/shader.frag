// gennuinly this is trash, please just provide your own, i suck with GLSL
// everything here is a bunch of copy pasting and stitching from multiple sources
#version 330 core
out vec4 FragColor;

in vec3 FragPos;
in vec3 Normal;
in vec2 TexCoords;

uniform sampler2D texture_diffuse1;
uniform vec3 viewPos;

// must match max_point_lights and max_directional_lights in astra.h
const int MAX_POINT_LIGHTS = 16;
const int MAX_DIRECTIONAL_LIGHTS = 16;

uniform int pointLightCount;
uniform vec3 pointLightPos[MAX_POINT_LIGHTS];
uniform vec3 pointLightColor[MAX_POINT_LIGHTS];

uniform int directionalLightCount;
uniform vec3 directionalLightDir[MAX_DIRECTIONAL_LIGHTS];    // the way the light travels
uniform vec3 directionalLightColor[MAX_DIRECTIONAL_LIGHTS];

// diffuse + specular for one light; toLight points from the surface to the light
vec3 shade(vec3 toLight, vec3 color, vec3 norm, vec3 viewDir)
{
    // Diffuse
    float diff = max(dot(norm, toLight), 0.0);
    vec3 diffuse = diff * color;

    // Specular, only on surfaces that face the light
    float specularStrength = 0.5;
    vec3 reflectDir = reflect(-toLight, norm);
    float spec = diff > 0.0 ? pow(max(dot(viewDir, reflectDir), 0.0), 32.0) : 0.0;
    vec3 specular = specularStrength * spec * color;

    return diffuse + specular;
}

void main()
{
    vec3 norm = normalize(Normal);
    vec3 viewDir = normalize(viewPos - FragPos);

    // one fixed ambient if there is any light at all, so it doesn't stack
    float ambientStrength = 0.3;
    bool hasLight = pointLightCount + directionalLightCount > 0;
    vec3 lighting = hasLight ? vec3(ambientStrength) : vec3(0.0);

    // a point light's direction depends on where the surface is
    for (int i = 0; i < min(pointLightCount, MAX_POINT_LIGHTS); i++) {
        lighting += shade(normalize(pointLightPos[i] - FragPos), pointLightColor[i], norm, viewDir);
    }

    // a directional light's direction is the same everywhere
    for (int i = 0; i < min(directionalLightCount, MAX_DIRECTIONAL_LIGHTS); i++) {
        lighting += shade(normalize(-directionalLightDir[i]), directionalLightColor[i], norm, viewDir);
    }

    vec4 texColor = texture(texture_diffuse1, TexCoords);
    vec3 result = lighting * texColor.rgb;
    FragColor = vec4(result, 1.0);
}