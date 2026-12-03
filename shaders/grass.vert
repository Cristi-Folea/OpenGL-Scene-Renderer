#version 330 core

layout(location = 0) in vec3 vPosition;
layout(location = 1) in vec3 vNormal;
layout(location = 2) in vec2 vTexCoords;

out vec3 vLocalPos;
out vec3 vWorldNormal;
out float vLayerRatio;

uniform mat4 model;
uniform mat4 view;
uniform mat4 projection;

uniform float layerIndex;   // 0.0 to totalLayers - 1.0
uniform float totalLayers;  // e.g., 24.0
uniform float grassHeight;  // e.g., 0.12
uniform float time;         // glfwGetTime()

void main() {
    float h = layerIndex / totalLayers;
    vLayerRatio = h;
    vLocalPos = vPosition;

    // Bend tips with wind while keeping roots (h = 0) anchored
    vec3 wind = vec3(
    sin(time * 2.2 + vPosition.x * 6.0),
    sin(time * 2.0 + vPosition.y * 6.0),
    cos(time * 1.8 + vPosition.z * 6.0)
    ) * 0.025 * (h * h);

    vec3 extrudedPos = vPosition + normalize(vNormal) * (h * grassHeight) + wind;

    vWorldNormal = mat3(transpose(inverse(model))) * vNormal;
    gl_Position = projection * view * model * vec4(extrudedPos, 1.0);
}