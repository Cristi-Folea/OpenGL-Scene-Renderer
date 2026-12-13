#version 410 core

#define POSITION_LOCATION 0
#define UV_LOCATION 2

layout(location = POSITION_LOCATION) in vec3 vPosition;
layout(location = UV_LOCATION) in vec2 vTexCoords;
out vec2 fTexCoords;
uniform mat4 lightSpaceTrMatrix;
uniform mat4 model;
void main()
{
    fTexCoords = vTexCoords;
    gl_Position = lightSpaceTrMatrix * model * vec4(vPosition, 1.0f);
}