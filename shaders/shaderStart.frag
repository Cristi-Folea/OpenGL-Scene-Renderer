#version 410 core

#define FOG_START 90.0 // unitati OpenGL
#define FOG_DENSITY 0.00065

#define HEADLIGHT_RANGE 7.0 // unitati OBJ
#define HEADLIGHT_COLOR vec3(4.0, 3.36, 2.32)
#define UFO_RANGE 20.0 // unitati OBJ
#define UFO_COLOR vec3(0.04, 1.25, 1.6)
#define UFO_POWER 3.0
#define BEAM_POWER 12.0

in vec3 modelPosition, worldNormal;
uniform bool isGrass;
in vec4 worldPosition;
in vec2 uv;
in float viewDepth;
out vec4 fColor;

uniform sampler2D diffuseTexture, specularTexture, emissionTexture;
uniform vec3 materialAmbient, materialDiffuse, materialSpecular, materialEmission;
uniform float shininess, alphaCutoff;
uniform bool  fogEnabled, showCascades, vanGlass, isUfo;
uniform vec3 cameraPosition, ambientColor, lightColor, lightDir, fogColor;

const int cascadeCount = 4;
uniform sampler2DArray shadowMap;
in vec4 fragPosLightSpace[cascadeCount];
int layer;
vec3 normal;
uniform float cascadeEnd[cascadeCount];

uniform samplerCubeArrayShadow pointShadowMaps;
uniform vec3 headlights[4], shipLight, shipCenter;
uniform float headlightFar, ufoShadowFar, sceneScale, vanLights, time, beamStrength;

const vec3 cascadeColors[cascadeCount] = vec3[](
    vec3(1,0,0), vec3(0,1,0), vec3(0,0,1), vec3(1,1,0)
);

float computePointLight(int index, vec3 toLight, vec3 normal, float range, float farPlane) {
    float dist = length(toLight);
    if (dist == 0.0 || dist >= farPlane)
        return 0.0;

    float diffuse = dot(normal, toLight / dist);
    if (diffuse <= 0.0) return 0.0;

    float bias = 0.2;
    float depth = (dist - bias) / farPlane;
    float visibility = texture(pointShadowMaps, vec4(-toLight, index), depth);

    float d = dist / range;
    return diffuse * visibility / (1.0 + d * d);
}

float computeShadow() {
    vec3 normalizedCoords = fragPosLightSpace[layer].xyz / fragPosLightSpace[layer].w;
    normalizedCoords = normalizedCoords * 0.5 + 0.5;
    if (normalizedCoords.z > 1.0)
        return 0.0;

    float closestDepth = texture(shadowMap, vec3(normalizedCoords.xy, layer)).r;
    float currentDepth = normalizedCoords.z;

    float bias = max(2.0 * (1.0 - dot(normal, lightDir)), 0.5);
    bias /= float(textureSize(shadowMap, 0).x);
    float shadow = currentDepth - bias > closestDepth ? 1.0 : 0.0;
    return shadow;
}

vec3 directionalLight(vec3 base, vec3 V) {
    vec3 ambient = ambientColor * materialAmbient * base;
    vec3 specular = materialSpecular * texture(specularTexture, uv).rgb;
    float intensity = dot(normal, lightDir);
    if (intensity <= 0.0) return ambient;

    vec3 H = normalize(lightDir + V);
    vec3 diffuse = base * intensity;
    specular *= pow(max(dot(normal, H), 0.0), max(shininess, 1.0));
    float shadow = computeShadow();
    return ambient + (1.0 - shadow) * lightColor * (diffuse + specular);
}

vec3 localLights(vec3 base, vec3 N) {
    vec3 position = worldPosition.xyz / sceneScale;
    vec3 color = vec3(0.0);
    if (vanLights > 0.0) {
        float light = 0.0;
        for (int i = 0; i < headlights.length(); i++)
            light += computePointLight(i, headlights[i] - position, N, HEADLIGHT_RANGE, headlightFar);
        color = base * light;
        const vec4 lampUV = vec4(0.548, 0.705, 0.616, 0.818);
        if (vanGlass && all(greaterThanEqual(uv, lampUV.xy)) && all(lessThanEqual(uv, lampUV.zw)))
            color += 0.5;
        color *= HEADLIGHT_COLOR * vanLights;
    }

    // Ultimul cubemap apartine OZN-ului.
    float pulse = 0.75 + 0.5 * sin(time * 2.5);
    float power = UFO_POWER * pulse + BEAM_POWER * beamStrength;
    float light = computePointLight(headlights.length(), shipLight - position, N, UFO_RANGE, ufoShadowFar);
    color += base * UFO_COLOR * power * light;
    if (isUfo) {
        float ring = abs(distance(modelPosition, shipCenter) - 22.0);
        color += UFO_COLOR * pulse * (1.0 - smoothstep(0.0, 0.65, ring));
    }
    return color;
}

void main() {
    normal = (isGrass || gl_FrontFacing) ? worldNormal : -worldNormal;
    normal = normalize(normal);

    vec4 texel = texture(diffuseTexture, uv);
    if (texel.a < alphaCutoff) discard;
    vec3 base = materialDiffuse * texel.rgb;
    if (isGrass)
        base = mix(vec3(0.04, 0.09, 0.012), vec3(0.30, 0.45, 0.08), 0.7 * uv.x + 0.3 * uv.y);
    vec3 toEye = cameraPosition - worldPosition.xyz;

    layer = 0;
    while (layer + 1 < cascadeCount && viewDepth > cascadeEnd[layer]) layer++;

    vec3 color = directionalLight(base, normalize(toEye));
    color += localLights(base, normal);
    color += materialEmission * texture(emissionTexture, uv).rgb;
    if (fogEnabled) {
        float fog = clamp((length(toEye) - FOG_START) * FOG_DENSITY, 0.0, 1.0);
        color = mix(color, fogColor, fog);
    }
    if (showCascades)
        color = mix(color, cascadeColors[layer], 0.15);
    fColor = vec4(color, 1.0);
}
