// gennuinly this is trash, please just provide your own, i suck with GLSL
// everything here is a bunch of copy pasting and stitching from multiple sources
#version 330 core
out vec4 FragColor;

in vec3 FragPos;
in vec3 Normal;
in vec2 TexCoords;

uniform sampler2D texture_diffuse1;
uniform vec3 viewPos;

// must match the maximums in astra.h
const int MAX_POINT_LIGHTS = 16;
const int MAX_DIRECTIONAL_LIGHTS = 16;
const int MAX_SHADOW_LIGHTS = 4;

uniform int pointLightCount;
uniform vec3 pointLightPos[MAX_POINT_LIGHTS];
uniform vec3 pointLightColor[MAX_POINT_LIGHTS];

uniform int directionalLightCount;
uniform vec3 directionalLightDir[MAX_DIRECTIONAL_LIGHTS];    // the way the light travels
uniform vec3 directionalLightColor[MAX_DIRECTIONAL_LIGHTS];
uniform int directionalShadowLayer[MAX_DIRECTIONAL_LIGHTS];  // -1 = no shadow

uniform sampler2DArray shadowMaps;
uniform mat4 lightSpace[MAX_SHADOW_LIGHTS];

// 1.0 = fully lit, 0.0 = fully in shadow
float visibility(int layer)
{
    if (layer < 0 || layer >= MAX_SHADOW_LIGHTS) return 1.0;

    // where this pixel lands in the light's view, moved into the 0 to 1 range
    vec4 lightPosition = lightSpace[layer] * vec4(FragPos, 1.0);
    vec3 coords = lightPosition.xyz / lightPosition.w * 0.5 + 0.5;
    if (coords.z > 1.0) return 1.0;  // past the far end of the map

    // average the 9 nearest texels so edges are softer
    vec2 texel = 1.0 / vec2(textureSize(shadowMaps, 0).xy);
    float bias = 0.0005;
    float lit = 0.0;
    for (int x = -1; x <= 1; x++) {
        for (int y = -1; y <= 1; y++) {
            vec2 spot = coords.xy + vec2(x, y) * texel;
            float closest = texture(shadowMaps, vec3(spot, float(layer))).r;
            lit += coords.z - bias > closest ? 0.0 : 1.0;
        }
    }
    return lit / 9.0;
}

// diffuse + specular for one light; toLight points from the surface to the light
vec3 shade(vec3 toLight, vec3 color, vec3 norm, vec3 viewDir)
{
    float diff = max(dot(norm, toLight), 0.0);
    vec3 diffuse = diff * color;

    // specular, only on surfaces that face the light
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

    for (int i = 0; i < min(pointLightCount, MAX_POINT_LIGHTS); i++) {
        lighting += shade(normalize(pointLightPos[i] - FragPos), pointLightColor[i], norm, viewDir);
    }

    // a shadow removes only its own light's share
    for (int i = 0; i < min(directionalLightCount, MAX_DIRECTIONAL_LIGHTS); i++) {
        vec3 sunlight = shade(normalize(-directionalLightDir[i]), directionalLightColor[i], norm, viewDir);
        lighting += sunlight * visibility(directionalShadowLayer[i]);
    }

    vec4 texColor = texture(texture_diffuse1, TexCoords);
    FragColor = vec4(lighting * texColor.rgb, 1.0);
}