#version 410 core

// Pragurile de luminozitate pentru selectia pixelilor.
#define BLOOM_THRESHOLD_LOW 0.42
#define BLOOM_THRESHOLD_HIGH 0.86

// Un nivel mipmap mai mare extinde haloul. Suma ponderilor este 1.
#define BLOOM_FINE_LOD 1.5
#define BLOOM_MEDIUM_LOD 3.0
#define BLOOM_WIDE_LOD 4.5
#define BLOOM_FINE_WEIGHT 0.25
#define BLOOM_MEDIUM_WEIGHT 0.45
#define BLOOM_WIDE_WEIGHT 0.30

in vec2 screen;
out vec4 color;
uniform sampler2D image;
uniform bool extract;
uniform float intensity;

void main() {
    vec2 uv = screen * 0.5 + 0.5;
    if (extract) {
        vec3 c = texture(image, uv).rgb;
        float brightness = max(c.r, max(c.g, c.b));
        color = vec4(c * smoothstep(BLOOM_THRESHOLD_LOW, BLOOM_THRESHOLD_HIGH, brightness), 1.0);
    } else {
        vec3 glow = BLOOM_FINE_WEIGHT * textureLod(image, uv, BLOOM_FINE_LOD).rgb
                  + BLOOM_MEDIUM_WEIGHT * textureLod(image, uv, BLOOM_MEDIUM_LOD).rgb
                  + BLOOM_WIDE_WEIGHT * textureLod(image, uv, BLOOM_WIDE_LOD).rgb;
        color = vec4(glow * intensity, 0.0);
    }
}
