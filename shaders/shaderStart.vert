#version 410 core

#define POSITION_LOCATION 0
#define NORMAL_LOCATION 1
#define UV_LOCATION 2

layout(location = POSITION_LOCATION) in vec3 vPosition;
layout(location = NORMAL_LOCATION) in vec3 vNormal;
layout(location = UV_LOCATION) in vec2 vTexCoords;

out vec3 modelPosition;
out vec3 fNormal;
out vec4 fPosEye;
out vec2 fTexCoords;

out vec4 worldPosition;

uniform mat4 model;
uniform mat4 view;
uniform mat4 projection;
uniform	mat3 normalMatrix;

void main()
{
    modelPosition = vPosition;
    worldPosition = model * vec4(vPosition, 1.0);
    fPosEye = view * worldPosition;
    fNormal = normalize(normalMatrix * vNormal);
    fTexCoords = vTexCoords;
    gl_Position = projection * fPosEye;
}
