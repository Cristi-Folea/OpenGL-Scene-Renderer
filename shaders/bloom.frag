#version 410 core

#define BLOOM_LOD 4.0 // Nivel mipmap mai mare = halou mai larg
#define BLOOM_THRESHOLD 0.12 // Prag de luminozitate [0, 1]

in vec2 uv;
out vec4 color;
uniform sampler2D image;
uniform float intensity;

void main() {
    vec3 glow = textureLod(image, uv, BLOOM_LOD).rgb;
    float brightness = max(glow.r, max(glow.g, glow.b));
    color = vec4(glow * intensity * smoothstep(BLOOM_THRESHOLD, 1.0, brightness), 0.0);
}
