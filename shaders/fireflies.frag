#version 410 core

#define FIREFLY_COLOR vec3(1.3, 1.6, 0.32)
#define CORE_RADIUS 0.35
#define HALO_STRENGTH 0.3

in float intensity;
out vec4 color;

void main() {
    float radius = length(gl_PointCoord * 2.0 - 1.0);
    float core = 1.0 - smoothstep(0.0, CORE_RADIUS, radius);
    float halo = 1.0 - smoothstep(0.0, 1.0, radius);
    color = vec4(FIREFLY_COLOR * intensity * (core + HALO_STRENGTH * halo), 1.0);
}
