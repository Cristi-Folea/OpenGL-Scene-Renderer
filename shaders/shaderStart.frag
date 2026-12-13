#version 410 core

// Umbre si vizualizarea cascadelor. Numarul corespunde celui din main.cpp.
#define CASCADE_COUNT 4
#define SUN_BIAS_MIN 0.4 // texeli
#define SUN_BIAS_SCALE 2.0
#define CASCADE_TINT 0.15
#define NEAR_CASCADE_COLOR vec3(1.0, 0.1, 0.1)
#define MIDDLE_CASCADE_COLOR vec3(0.1, 1.0, 0.1)
#define FAR_CASCADE_COLOR vec3(0.1, 0.3, 1.0)
#define DISTANT_CASCADE_COLOR vec3(1.0, 0.8, 0.1)

// Distante in unitati OpenGL.
#define FOG_START 90.0
#define FOG_DENSITY 0.00065

#define HEADLIGHT_COUNT 4
#define POINT_BIAS 0.05 // Unitati OBJ
#define POINT_MAX_BIAS 0.45
#define POINT_MIN_COS 0.1
#define POINT_FADE_START 0.8
#define HEADLIGHT_COLOR vec3(1.0, 0.84, 0.58)
#define HEADLIGHT_POWER 4.0
#define HEADLIGHT_RANGE 7.0 // Distanta de injumatatire in unitati OBJ
#define HEADLIGHT_UV vec4(0.548, 0.705, 0.616, 0.818)
#define HEADLIGHT_GLOW 2.0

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
uniform float vanLights;
uniform vec3 headlights[HEADLIGHT_COUNT];
uniform samplerCubeArrayShadow pointShadowMaps;
uniform float headlightFar;
uniform float ufoShadowFar;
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

// Pozitiile, razele si distantele sunt in unitati OBJ.
float computePointLight(int index, vec3 toLight, vec3 normal, float range, float farPlane) {
    float dist = length(toLight);
    if (dist == 0.0 || dist >= farPlane)
        return 0.0;

    float diffuse = dot(normal, toLight / dist);
    if (diffuse <= 0.0) return 0.0;

    // Un texel acopera o distanta mai mare departe de lumina.
    float texel = 2.0 * dist / float(textureSize(pointShadowMaps, 0).x);
    float slope = sqrt(max(1.0 - diffuse * diffuse, 0.0)) / max(diffuse, POINT_MIN_COS);
    float bias = clamp(texel * slope, POINT_BIAS, POINT_MAX_BIAS);
    float depth = (dist - bias) / farPlane;
    float visibility = texture(pointShadowMaps, vec4(-toLight, index), depth);

    float d = dist / range;
    float fade = 1.0 - smoothstep(POINT_FADE_START, 1.0, dist / farPlane);
    return diffuse * visibility * fade / (1.0 + d * d);
}

float computeFog(float distanceToEye) {
    float distanceInFog = max(distanceToEye - FOG_START, 0.0);
    return 1.0 - exp(-FOG_DENSITY * distanceInFog);
}


float sampleShadow(int layer, float diffuse) {
    // Proiectia ortografica a cascadei pastreaza w = 1.
    vec3 uvz = (lightMatrices[layer] * worldPosition).xyz * 0.5 + 0.5;
    if (uvz.z > 1.0) return 0.0;

    float depth = texture(shadowMap, vec3(uvz.xy, layer)).r;
    float bias = max(SUN_BIAS_SCALE * (1.0 - diffuse), SUN_BIAS_MIN);
    return uvz.z - bias * depthPerTexel[layer] > depth ? 1.0 : 0.0;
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
    vec3 H = normalize(lightDir + V);
    float diffuse = max(dot(N, lightDir), 0.0);
    float highlight = diffuse > 0.0 ? pow(max(dot(N, H), 0.0), max(shininess, 1.0)) : 0.0;
    vec3 specular = materialSpecular * texture(specularTexture, fTexCoords).rgb;
    vec3 ambient = ambientColor * materialAmbient * base;
    vec3 direct = diffuse * base + highlight * specular;
    return ambient + lightColor * (1.0 - computeShadow(layer, diffuse)) * direct;
}

vec3 computeHeadlights(vec3 base, vec3 position, vec3 N) {
    float light = 0.0;
    for (int i = 0; i < HEADLIGHT_COUNT; i++)
        light += computePointLight(i, headlights[i] - position, N, HEADLIGHT_RANGE, headlightFar);

    vec3 color = HEADLIGHT_POWER * HEADLIGHT_COLOR * base * light;
    if (vanGlass && insideLamp(HEADLIGHT_UV))
        color += HEADLIGHT_COLOR * HEADLIGHT_GLOW;
    return vanLights * color;
}

vec3 computeUfoPointLight(vec3 base, vec3 position, vec3 N, float intensity) {
    float light = computePointLight(HEADLIGHT_COUNT, shipLight - position, N, SHIP_LIGHT_RANGE / sceneScale, ufoShadowFar);
    float power = SHIP_LIGHT_POWER * intensity + BEAM_POWER * beamStrength;
    return base * UFO_COLOR * power * light;
}

void main() {
    vec3 N;
    if (flatShading) {
        // Normala geometrica a triunghiului, orientata spre camera.
        N = normalize(cross(dFdx(fPosEye.xyz), dFdy(fPosEye.xyz)));
    } else {
        N = normalize(gl_FrontFacing ? fNormal : -fNormal);
    }

    vec4 texel = texture(diffuseTexture, fTexCoords);
    if (texel.a < alphaCutoff) discard;

    vec3 base = materialDiffuse * texel.rgb;
    vec3 V = normalize(-fPosEye.xyz);
    int layer = cascadeLayer(-fPosEye.z);

    vec3 color = computeDirectionalLight(base, N, V, layer);
    color += materialEmission * texture(emissionTexture, fTexCoords).rgb;

    // Rotatia inversa a camerei aduce normala in spatiul lumii o singura data.
    vec3 worldNormal = transpose(mat3(view)) * N;
    vec3 position = worldPosition.xyz / sceneScale;
    if (vanLights > 0.0)
        color += computeHeadlights(base, position, worldNormal);
    float intensity = UFO_MIN_LIGHT + 0.5 + 0.5 * sin(time * UFO_PULSE_SPEED);
    color += computeUfoPointLight(base, position, worldNormal, intensity);
    if (isUfo) {
        float radius = length(modelPosition - UFO_CENTER);
        float ring = 1.0 - smoothstep(0.0, UFO_RING_WIDTH, abs(radius - UFO_RING_RADIUS));
        color += UFO_COLOR * ring * intensity;
    }

    if (fogEnabled)
        color = mix(color, fogColor, computeFog(length(fPosEye.xyz)));
    if (showCascades)
        color = mix(color, cascadeColors[layer], CASCADE_TINT);
    fColor = vec4(color, 1.0);
}
