#version 410 core

uniform mat4 inverseVP;
out vec3 direction;

void main() {
    // Un triunghi acopera tot ecranul la adancimea maxima.
    const vec2 corners[3] = vec2[3](vec2(-1, -1), vec2(3, -1), vec2(-1, 3));
    gl_Position = vec4(corners[gl_VertexID], 1.0, 1.0);
    direction = (inverseVP * gl_Position).xyz;
}
