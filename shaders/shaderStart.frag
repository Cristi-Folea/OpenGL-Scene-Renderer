#version 410 core

// Umbre si vizualizarea cascadelor. Numarul corespunde celui din main.cpp.
#define CASCADE_COUNT 4
#define CASCADE_TINT 0.15
#define NEAR_CASCADE_COLOR vec3(1.0, 0.1, 0.1)
#define MIDDLE_CASCADE_COLOR vec3(0.1, 1.0, 0.1)
#define FAR_CASCADE_COLOR vec3(0.1, 0.3, 1.0)
#define DISTANT_CASCADE_COLOR vec3(1.0, 0.8, 0.1)

// Distante in unitati OpenGL.
#define FOG_START 90.0
#define FOG_DENSITY 0.00065
#define FLASH_INNER_COS 0.975
#define FLASH_OUTER_COS 0.92
#define FLASH_RANGE 16.0
#define FLASH_COLOR vec3(2.4, 2.2, 1.8)

#define HEADLIGHT_COUNT 4
#define HEADLIGHT_BIAS 0.05 // Unitati OBJ
#define HEADLIGHT_MAX_BIAS 0.45
#define HEADLIGHT_MIN_COS 0.1
#define HEADLIGHT_FADE_START 0.8
#define HEADLIGHT_COLOR vec3(1.0, 0.84, 0.58)
#define HEADLIGHT_POWER 4.0
#define HEADLIGHT_RANGE 7.0
#define HEADLIGHT_GLOW 2.0
#define TAILLIGHT_COLOR vec3(1.4, 0.025, 0.008)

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
uniform bool flatShading;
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

float computeAttenuation(float d, float range) {
    float quadratic = 1.0 / (range * range);
    return 1.0 / (1  + quadratic * d * d);
}

// Cubemap-ul se citeste in directia de la far spre fragment.
float headlightVisibility(int index, vec3 ray, float dist, float diffuse) {
    float texel = 2.0 * dist / float(textureSize(headlightMaps, 0).x);
    float slope = sqrt(max(1.0 - diffuse * diffuse, 0.0)) / max(diffuse, HEADLIGHT_MIN_COS);
    float bias = clamp(texel * slope, HEADLIGHT_BIAS, HEADLIGHT_MAX_BIAS);
    float depth = (dist - bias) / headlightFar;
    return texture(headlightMaps, vec4(ray, float(index)), depth);
}

float computePointLight(int index, vec3 N) {
    vec3 toLight = headlights[index] - worldPosition.xyz / sceneScale;
    float dist = length(toLight);
    if (dist == 0.0 || dist >= headlightFar)
        return 0.0;

    vec3 lightDirEye = normalize(mat3(view) * toLight);
    float diffuse = max(dot(N, lightDirEye), 0.0);
    float attenuation = computeAttenuation(dist, HEADLIGHT_RANGE);

    float visibility = headlightVisibility(index, -toLight, dist, diffuse);
    float fade = 1.0 - smoothstep(HEADLIGHT_FADE_START, 1.0, dist / headlightFar);
    return diffuse * attenuation * fade * visibility;
}

float computeFog(float distanceToEye) {
    float distanceInFog = max(distanceToEye - FOG_START, 0.0);
    return 1.0 - exp(-FOG_DENSITY * distanceInFog);
}


float sampleShadow(int layer, float diffuse)
{
    vec4 fragPosLightSpace = lightMatrices[layer] * worldPosition;
    vec3 normalizedCoords = fragPosLightSpace.xyz / fragPosLightSpace.w;
    normalizedCoords = normalizedCoords * 0.5 + 0.5;

    if (normalizedCoords.z > 1.0)
        return 0.0;

    float closestDepth = texture(shadowMap, vec3(normalizedCoords.xy, layer)).r;
    float currentDepth = normalizedCoords.z;

    // diffuse contine deja max(dot(N, L), 0.0).
    float bias = max(2.0 * (1.0 - diffuse), 0.4);
    bias *= depthPerTexel[layer];
    return currentDepth - bias > closestDepth ? 1.0 : 0.0;
}

int cascadeLayer(float depth) {
    int layer = 0;
    while (layer < CASCADE_COUNT - 1 && depth > cascadeEnd[layer])
        layer++;
    return layer;
}

float computeShadow(int layer, float diffuse) {
    float depth = -fPosEye.z;
    float shadow = sampleShadow(layer, diffuse);
    float end = cascadeEnd[layer];
    if (layer < CASCADE_COUNT - 1 && depth > cascadeBlendStart * end) {
        float blend = smoothstep(cascadeBlendStart * end, end, depth);
        shadow = mix(shadow, sampleShadow(layer + 1, diffuse), blend);
    }
    return shadow;
}

vec3 computeDirectionalLight(vec3 base, vec3 N, vec3 V, int layer) {
    vec3 L = normalize(lightDir);
    vec3 H = normalize(L + V);
    float diffuse = max(dot(N, L), 0.0);
    float highlight = diffuse > 0.0 ? pow(max(dot(N, H), 0.0), max(shininess, 1.0)) : 0.0;
    vec3 specular = materialSpecular * texture(specularTexture, fTexCoords).rgb;
    vec3 ambient = ambientColor * materialAmbient * base;
    vec3 direct = diffuse * base + highlight * specular;
    return ambient + lightColor * (1.0 - computeShadow(layer, diffuse)) * direct;
}

vec3 computeSpotLight(vec3 base, vec3 N, vec3 V, float distanceToEye) {
    float cone = smoothstep(FLASH_OUTER_COS, FLASH_INNER_COS, V.z);
    float attenuation = computeAttenuation(distanceToEye, FLASH_RANGE);
    return FLASH_COLOR * base * cone * max(dot(N, V), 0.0) * attenuation;
}

vec3 computeHeadlights(vec3 base, vec3 N) {
    float light = 0.0;
    for (int i = 0; i < HEADLIGHT_COUNT; i++)
        light += computePointLight(i, N);

    vec3 color = HEADLIGHT_POWER * HEADLIGHT_COLOR * base * light;
    return vanLights * color;
}

vec3 computeUfoLight(vec3 base, vec3 N) {
    vec3 toShip = shipLight - fPosEye.xyz;
    float attenuation = computeAttenuation(length(toShip), SHIP_LIGHT_RANGE);
    float facing = max(dot(N, normalize(toShip)), 0.0);
    float pulse = 0.5 + 0.5 * sin(time * UFO_PULSE_SPEED);
    float power = SHIP_LIGHT_POWER * (UFO_MIN_LIGHT + pulse) + BEAM_POWER * beamStrength;
    vec3 color = base * UFO_COLOR * power * facing * attenuation;

    // Inelul ramane in coordonatele modelului, inclusiv pe nava animata.
    if (isUfo) {
        float radius = length(modelPosition - UFO_CENTER);
        float ring = 1.0 - smoothstep(0.0, UFO_RING_WIDTH, abs(radius - UFO_RING_RADIUS));
        color += UFO_COLOR * ring * (UFO_MIN_LIGHT + pulse);
    }
    return color;
}

void main() {
    vec3 N = normalize(fNormal);
    if (flatShading) {
        // Normala geometrica a triunghiului, orientata spre camera.
        N = normalize(cross(dFdx(fPosEye.xyz), dFdy(fPosEye.xyz)));
    } else if (!gl_FrontFacing) {
        N = -N;
    }

    vec4 texel = texture(diffuseTexture, fTexCoords);
    if (texel.a < alphaCutoff) discard;

    vec3 base = materialDiffuse * texel.rgb;
    vec3 V = normalize(-fPosEye.xyz);
    float distanceToEye = length(fPosEye.xyz);
    int layer = cascadeLayer(-fPosEye.z);

    vec3 color = computeDirectionalLight(base, N, V, layer);
    color += materialEmission * texture(emissionTexture, fTexCoords).rgb;
    if (flashlight)
        color += computeSpotLight(base, N, V, distanceToEye);
    if (vanLights > 0.0)
        color += computeHeadlights(base, N);
    color += computeUfoLight(base, N);

    if (fogEnabled)
        color = mix(color, fogColor, computeFog(distanceToEye));
    if (showCascades)
        color = mix(color, cascadeColors[layer], CASCADE_TINT);
    fColor = vec4(color, 1.0);
}
