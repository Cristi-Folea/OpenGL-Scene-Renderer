#version 410 core

#define FULLSCREEN_VERTEX_COUNT 4
out vec2 screen;

void main() {
    // Cele patru colturi ale ecranului, desenate cu GL_TRIANGLE_STRIP.
    vec2 corners[FULLSCREEN_VERTEX_COUNT] = vec2[FULLSCREEN_VERTEX_COUNT](
        vec2(-1, -1), vec2(1, -1),
        vec2(-1,  1), vec2(1,  1)
    );
    screen = corners[gl_VertexID];
    gl_Position = vec4(screen, 0.0, 1.0);
}
