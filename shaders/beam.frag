#version 410 core

#define BEAM_COLOR vec3(0.015, 0.25, 0.32)
#define BASE_GLOW 0.25

uniform float strength;
in float height;
out vec4 color;

void main() {
    color = vec4(BEAM_COLOR * strength * (BASE_GLOW + height), 1.0);
}
