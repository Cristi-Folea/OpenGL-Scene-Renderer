#version 410 core

#define POSITION_LOCATION 0
#define UV_LOCATION 2

layout(location = POSITION_LOCATION) in vec3 vPosition;
layout(location = UV_LOCATION) in vec2 vTexCoords;
out vec2 fTexCoords;
out vec3 worldPos;
uniform mat4 lightSpaceTrMatrix;
uniform mat4 model;
void main()
{
    fTexCoords = vTexCoords;
    worldPos = (model * vec4(vPosition, 1.0)).xyz;
    gl_Position = lightSpaceTrMatrix * vec4(worldPos, 1.0);
}