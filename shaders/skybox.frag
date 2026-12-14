#version 410 core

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

    const float horizonHeight = 0.35;
    float horizon = 1.0 - smoothstep(0.0, horizonHeight, abs(ray.y));
    float sunset = 1.0 - smoothstep(0.0, horizonHeight, abs(sunDirection.y));
    sky = mix(sky, vec3(1.0, 0.28, 0.08), horizon * sunset);

    // Luna se afla in directia opusa soarelui.
    if (ray.y > 0.0) {
        float alignment = dot(ray, sunDirection);
        vec3 glow = alignment > 0.0 ? vec3(1.0, 0.65, 0.3) : vec3(0.12, 0.18, 0.3);
        sky += glow * pow(abs(alignment), 350.0);
        // Pragul este cosinusul razei discului.
        if (abs(alignment) > 0.9997) sky = vec3(1.0);
    }

    if (fogEnabled)
        sky = mix(sky, fogColor, ray.y > 0.0 ? horizon : 1.0);
    color = vec4(sky, 1.0);
}
