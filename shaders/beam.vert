#version 410 core

uniform mat4 viewProjection;
uniform vec3 top;
uniform float bottom;
uniform float sceneScale;
uniform int segments;
out float height;

void main() {
    // Alternam intre cercul de jos si cel de sus.
    height = float(gl_VertexID % 2);
    const float pi = 3.1416;
    float angle = 2.0 * pi * float(gl_VertexID / 2) / float(segments);
    float radius = mix(17.0, 6.0, height);
    vec3 position = top;
    position.y = mix(bottom, top.y, height);
    position.xz += radius * vec2(cos(angle), sin(angle));
    gl_Position = viewProjection * vec4(position * sceneScale, 1.0);
}
