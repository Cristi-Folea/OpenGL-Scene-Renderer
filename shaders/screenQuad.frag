#version 410 core

in vec2 fTexCoords;

out vec4 fColor;

uniform sampler2DArray depthMap;
uniform int depthLayer;
uniform int showDepthMap;

void main() 
{
    if (showDepthMap == 1) {
        fColor = vec4(vec3(texture(depthMap, vec3(fTexCoords, float(depthLayer))).r), 1.0f);
    }
    else {
        vec3 horizonColor = vec3(0.65f, 0.78f, 0.9f);
        vec3 zenithColor = vec3(0.12f, 0.32f, 0.62f);
        float skyHeight = smoothstep(0.0f, 1.0f, fTexCoords.y);
        fColor = vec4(mix(horizonColor, zenithColor, skyHeight), 1.0f);
    }
}
