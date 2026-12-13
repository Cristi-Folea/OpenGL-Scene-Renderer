#version 410 core

#define FOG_HORIZON_HEIGHT 0.32
#define NIGHT_SKY_FULL 0.85
#define SUNSET_ELEVATION_LIMIT 0.35
#define HORIZON_BAND_HEIGHT 0.35
#define SUNSET_COLOR vec3(1.0, 0.28, 0.08)
#define SUNSET_INTENSITY 0.8

// Pragul este cosinusul razei unghiulare. Mai aproape de 1 inseamna un disc mai mic.
#define SUN_DISC_COS 0.99975
#define MOON_DISC_COS 0.99965
#define SUN_DISC_COLOR vec3(1.0, 1.0, 0.9)
#define MOON_DISC_COLOR vec3(0.8, 0.9, 1.0)

// Un exponent mai mare concentreaza lumina in jurul discului.
#define SUN_GLOW_EXPONENT 300.0
#define MOON_GLOW_EXPONENT 500.0
#define SUN_GLOW_COLOR vec3(1.0, 0.65, 0.3)
#define MOON_GLOW_COLOR vec3(0.12, 0.18, 0.3)

in vec3 direction;
out vec4 color;

uniform samplerCube dayMap;
uniform samplerCube nightMap;
uniform vec3 sunDirection;
uniform float nightFactor;
uniform bool fogEnabled;
uniform vec3 fogColor;

void main() {
    vec3 ray = normalize(direction);

    // Combinam imaginile de zi si de noapte.
    vec3 day = texture(dayMap, ray).rgb;
    vec3 night = texture(nightMap, ray).rgb;
    vec3 sky = mix(day, night, smoothstep(0.0, NIGHT_SKY_FULL, nightFactor));

    // Orizontul devine portocaliu cand soarele apune sau rasare.
    float sunset = 1.0 - smoothstep(0.0, SUNSET_ELEVATION_LIMIT, abs(sunDirection.y));
    float horizon = 1.0 - smoothstep(0.0, HORIZON_BAND_HEIGHT, abs(ray.y));
    sky = mix(sky, SUNSET_COLOR, sunset * horizon * SUNSET_INTENSITY);

    // Doua directii normalizate au produsul scalar 1 cand coincid.
    if (ray.y > 0.0) {
        float sun = max(dot(ray, sunDirection), 0.0);
        float moon = max(dot(ray, -sunDirection), 0.0);

        sky += SUN_GLOW_COLOR * pow(sun, SUN_GLOW_EXPONENT);
        sky += MOON_GLOW_COLOR * pow(moon, MOON_GLOW_EXPONENT);

        if (sun > SUN_DISC_COS)
            sky = SUN_DISC_COLOR;
        if (moon > MOON_DISC_COS)
            sky = MOON_DISC_COLOR;
    }

    if (fogEnabled)
        sky = mix(fogColor, sky, smoothstep(0.0, FOG_HORIZON_HEIGHT, ray.y));

    color = vec4(sky, 1.0);
}
