#version 410 core

#define PI  3.1416
#define TOP_RADIUS 6.0
#define BASE_RADIUS 17.0

uniform mat4 viewProjection;
uniform vec3 top;
uniform float bottom;
uniform float sceneScale;
uniform int segments;
out float height;

void main() {
    // Alternam intre cercul de jos si cel de sus.
    height = float(gl_VertexID % 2);
    float angle = 2 * PI * float(gl_VertexID / 2) / float(segments);
    float radius = mix(BASE_RADIUS, TOP_RADIUS, height);
    vec3 position = top;
    position.y = mix(bottom, top.y, height);
    position.xz += radius * vec2(cos(angle), sin(angle));
    gl_Position = viewProjection * vec4(position * sceneScale, 1.0);
}
