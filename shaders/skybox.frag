#version 410 core

#define HORIZON_HEIGHT 0.35
#define SUNSET_COLOR vec3(1.0, 0.28, 0.08)
#define DISC_COS 0.9997 // Cosinusul razei unghiulare
#define GLOW_EXPONENT 350.0
#define SUN_GLOW vec3(1.0, 0.65, 0.3)
#define MOON_GLOW vec3(0.12, 0.18, 0.3)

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

    vec3 sky = mix(texture(dayMap, ray).rgb, texture(nightMap, ray).rgb, nightFactor);

    float horizon = 1.0 - smoothstep(0.0, HORIZON_HEIGHT, abs(ray.y));
    float sunset = 1.0 - smoothstep(0.0, HORIZON_HEIGHT, abs(sunDirection.y));
    sky = mix(sky, SUNSET_COLOR, horizon * sunset);

    // Luna se afla in directia opusa soarelui.
    if (ray.y > 0.0) {
        float alignment = dot(ray, sunDirection);
        vec3 glow = alignment > 0.0 ? SUN_GLOW : MOON_GLOW;
        sky += glow * pow(abs(alignment), GLOW_EXPONENT);
        if (abs(alignment) > DISC_COS) sky = vec3(1.0);
    }

    if (fogEnabled)
        sky = mix(sky, fogColor, ray.y > 0.0 ? horizon : 1.0);
    color = vec4(sky, 1.0);
}
