#version 410 core

layout(location = 0) in vec3 vPosition;
layout(location = 2) in vec2 vTexCoords;
out vec2 fTexCoords;
out vec3 worldPos;
uniform mat4 lightSpaceTrMatrix;
uniform mat4 model;
void main()
{
    fTexCoords = vTexCoords;
    vec4 worldPosition = model * vec4(vPosition, 1.0);
    worldPos = worldPosition.xyz;
    gl_Position = lightSpaceTrMatrix * worldPosition;
}
