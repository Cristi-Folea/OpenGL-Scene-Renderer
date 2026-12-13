#version 410 core

// Umbre si vizualizarea cascadelor. Numarul corespunde celui din main.cpp.
#define CASCADE_COUNT 4
#define CASCADE_TINT 0.15
#define NEAR_CASCADE_COLOR vec3(1.0, 0.1, 0.1)
#define MIDDLE_CASCADE_COLOR vec3(0.1, 1.0, 0.1)
#define FAR_CASCADE_COLOR vec3(0.1, 0.3, 1.0)
#define DISTANT_CASCADE_COLOR vec3(1.0, 0.8, 0.1)
#define PCF_RADIUS 1              // Raza 1 inseamna un filtru de 3 x 3.
#define MIN_LIGHT_COS 0.1
#define SLOPE_BIAS_SCALE 1.5
#define MIN_BIAS_TEXELS 0.15
#define MAX_BIAS_TEXELS 4.0
#define MIN_SHININESS 1.0

// Distante in unitati OpenGL.
#define FOG_START 12.0
#define FOG_DENSITY 0.0065
#define GROUND_FOG_HEIGHT 15.0
#define GROUND_FOG_DENSITY 0.005
#define FLASH_INNER_COS 0.975
#define FLASH_OUTER_COS 0.92
#define FLASH_RANGE 16.0
#define FLASH_COLOR vec3(2.4, 2.2, 1.8)

#define HEADLIGHT_COUNT 4
#define HEADLIGHT_BIAS 0.05 // Unitati OBJ
#define HEADLIGHT_MAX_BIAS 0.45
#define HEADLIGHT_FADE_START 0.8
#define HEADLIGHT_COLOR vec3(1.0, 0.84, 0.58)
#define HEADLIGHT_POWER 4.0
#define HEADLIGHT_RANGE 7.0 // Distanta in unitati OBJ la care intensitatea se injumatateste.
#define HEADLIGHT_GLOW 2.0
#define TAILLIGHT_COLOR vec3(1.4, 0.025, 0.008)
// Dreptunghiuri UV din textura comuna a geamurilor si lampilor.
#define HEADLIGHT_UV vec4(0.548, 0.705, 0.616, 0.818)
#define TAILLIGHT_UV vec4(0.507, 0.590, 0.586, 0.700)

// Coordonate locale din modelul exportat.
#define UFO_CENTER vec3(-8.125, 6.795, 111.127)
#define SHIP_LIGHT_RANGE 10.0
#define SHIP_LIGHT_POWER 3.0
#define BEAM_POWER 12.0
#define UFO_RING_RADIUS 22.0
#define UFO_RING_WIDTH 0.65
#define UFO_PULSE_SPEED 2.5
#define UFO_MIN_LIGHT 0.25
#define UFO_COLOR vec3(0.04, 1.25, 1.6)

in vec3 modelPosition;
in vec3 fNormal;
in vec4 fPosEye;
in vec2 fTexCoords;
in vec4 worldPosition;

out vec4 fColor;

//lighting
uniform vec3 ambientColor;
uniform	vec3 lightDir;
uniform	vec3 lightColor;

//texture
uniform sampler2D diffuseTexture;
uniform sampler2D specularTexture;
uniform sampler2DArray shadowMap;
uniform mat4 lightMatrices[CASCADE_COUNT];
uniform float cascadeEnd[CASCADE_COUNT];
uniform float depthPerTexel[CASCADE_COUNT];
uniform bool showCascades;
uniform float cascadeBlendStart;
uniform float alphaCutoff;

const vec3 cascadeColors[CASCADE_COUNT] = vec3[CASCADE_COUNT](
    NEAR_CASCADE_COLOR, MIDDLE_CASCADE_COLOR, FAR_CASCADE_COLOR, DISTANT_CASCADE_COLOR
);

uniform sampler2D emissionTexture;
uniform vec3 materialAmbient;
uniform vec3 materialDiffuse;
uniform vec3 materialSpecular;
uniform vec3 materialEmission;
uniform float shininess;
uniform bool fogEnabled;
uniform vec3 fogColor;
uniform bool flashlight;
uniform float vanLights;
uniform vec3 headlights[HEADLIGHT_COUNT];
uniform samplerCubeArrayShadow headlightMaps;
uniform float headlightFar;
uniform float sceneScale;
uniform bool vanGlass;
uniform mat4 view;
uniform bool isUfo;
uniform vec3 shipLight;
uniform float beamStrength;
uniform float time;

bool insideLamp(vec4 bounds) {
    return all(greaterThanEqual(fTexCoords, bounds.xy)) && all(lessThanEqual(fTexCoords, bounds.zw));
}

float pointLight(int index, vec3 normal) {
    vec3 ray = worldPosition.xyz / sceneScale - headlights[index];
    float distanceToLight = length(ray);
    if (distanceToLight >= headlightFar || distanceToLight == 0.0)
        return 0.0;

    float diffuse = max(dot(normal, -normalize(ray)), 0.0);
    float distanceRatio = distanceToLight / HEADLIGHT_RANGE;
    float attenuation = 1.0 / (1.0 + distanceRatio * distanceRatio);
    float fade = 1.0 - smoothstep(HEADLIGHT_FADE_START, 1.0, distanceToLight / headlightFar);

    // Comparam distanta pana la fragment cu primul obstacol vazut de far.
    float texel = 2.0 * distanceToLight / float(textureSize(headlightMaps, 0).x);
    float slope = sqrt(max(1.0 - diffuse * diffuse, 0.0)) / max(diffuse, MIN_LIGHT_COS);
    float bias = clamp(texel * slope, HEADLIGHT_BIAS, HEADLIGHT_MAX_BIAS);
    float depth = (distanceToLight - bias) / headlightFar;
    float visibility = texture(headlightMaps, vec4(ray, float(index)), depth);
    return diffuse * attenuation * fade * visibility;
}

float fogAmount(float distanceToEye) {
    float distanceInFog = max(distanceToEye - FOG_START, 0.0);
    float ground = 1.0 - smoothstep(0.0, GROUND_FOG_HEIGHT, worldPosition.y);
    float density = FOG_DENSITY + ground * GROUND_FOG_DENSITY;
    return 1.0 - exp(-density * distanceInFog);
}

float sampleShadow(int layer, float diffuse)
{
    vec4 clip = lightMatrices[layer] * worldPosition;
    vec3 uv = clip.xyz / clip.w * 0.5 + 0.5;
    if (any(lessThan(uv, vec3(0))) || any(greaterThan(uv, vec3(1))))
        return 0.0;

    // Scale the bias by the surface slope and the cascade's texel size.
    float slope = sqrt(max(1.0 - diffuse * diffuse, 0.0)) / max(diffuse, MIN_LIGHT_COS);
    float bias = depthPerTexel[layer] * clamp(SLOPE_BIAS_SCALE * slope, MIN_BIAS_TEXELS, MAX_BIAS_TEXELS);
    vec2 texel = 1.0 / vec2(textureSize(shadowMap, 0).xy);
    float shadow = 0.0;
    for (int x = -PCF_RADIUS; x <= PCF_RADIUS; x++) {
        for (int y = -PCF_RADIUS; y <= PCF_RADIUS; y++) {
            vec2 offset = vec2(x, y) * texel;
            float depth = texture(shadowMap, vec3(uv.xy + offset, layer)).r;
            if (uv.z - bias > depth)
                shadow += 1.0;
        }
    }
    int diameter = 2 * PCF_RADIUS + 1;
    return shadow / float(diameter * diameter);
}

void main()
{
    vec4 texel = texture(diffuseTexture, fTexCoords);
    if (texel.a < alphaCutoff) discard;

    vec3 base = materialDiffuse * texel.rgb;
    vec3 specular = materialSpecular * texture(specularTexture, fTexCoords).rgb;
    vec3 emission = materialEmission * texture(emissionTexture, fTexCoords).rgb;

    vec3 N = normalize(fNormal);
    if (!gl_FrontFacing)
        N = -N;
    vec3 L = normalize(lightDir);
    vec3 V = normalize(-fPosEye.xyz);
    vec3 H = normalize(L + V);
    float diffuse = max(dot(N, L), 0.0);
    float highlight = diffuse > 0.0
        ? pow(max(dot(N, H), 0.0), max(shininess, MIN_SHININESS)) : 0.0;

    float distanceEye = -fPosEye.z;
    int layer = 0;
    while (layer < CASCADE_COUNT - 1 && distanceEye > cascadeEnd[layer])
        layer++;

    float shadow = sampleShadow(layer, diffuse);
    float end = cascadeEnd[layer];
    if (layer < CASCADE_COUNT - 1 && distanceEye > cascadeBlendStart * end) {
        float blend = smoothstep(cascadeBlendStart * end, end, distanceEye);
        shadow = mix(shadow, sampleShadow(layer + 1, diffuse), blend);
    }

    vec3 ambient = ambientColor * materialAmbient * base;
    vec3 direct = diffuse * base + highlight * specular;
    vec3 color = ambient + lightColor * (1.0 - shadow) * direct + emission;
    float distanceToEye = length(fPosEye.xyz);
    if (flashlight) {
        // In spatiul camerei, centrul fasciculului este pe axa -Z.
        float cone = smoothstep(FLASH_OUTER_COS, FLASH_INNER_COS, V.z);
        float distanceRatio = distanceToEye / FLASH_RANGE;
        color += FLASH_COLOR * base * cone * max(dot(N, V), 0.0) / (1.0 + distanceRatio * distanceRatio);
    }

    if (vanLights > 0.0) {
        vec3 worldNormal = transpose(mat3(view)) * N;
        float light = 0.0;
        for (int i = 0; i < HEADLIGHT_COUNT; i++)
            light += pointLight(i, worldNormal);
        color += vanLights * HEADLIGHT_POWER * HEADLIGHT_COLOR * base * light;
        if (vanGlass && insideLamp(HEADLIGHT_UV))
            color += vanLights * HEADLIGHT_COLOR * HEADLIGHT_GLOW;
        if (vanGlass && insideLamp(TAILLIGHT_UV))
            color += vanLights * TAILLIGHT_COLOR;
    }

    // Lumina punctiforma sub nava, in spatiul camerei.
    vec3 toShip = shipLight - fPosEye.xyz;
    float lightDistance = length(toShip) / SHIP_LIGHT_RANGE;
    float attenuation = 1.0 / (1.0 + lightDistance * lightDistance);
    float facing = max(dot(N, normalize(toShip)), 0.0);
    float pulse = 0.5 + 0.5 * sin(time * UFO_PULSE_SPEED);
    float power = SHIP_LIGHT_POWER * (UFO_MIN_LIGHT + pulse) + BEAM_POWER * beamStrength;
    color += base * UFO_COLOR * power * facing * attenuation;

    if (isUfo) {
        float radius = length(modelPosition - UFO_CENTER);
        float ring = 1.0 - smoothstep(0.0, UFO_RING_WIDTH, abs(radius - UFO_RING_RADIUS));
        color += UFO_COLOR * ring * (UFO_MIN_LIGHT + pulse);
    }

    if (fogEnabled)
        color = mix(color, fogColor, fogAmount(distanceToEye));
    if (showCascades)
        color = mix(color, cascadeColors[layer], CASCADE_TINT);
    fColor = vec4(color, 1.0);
}
