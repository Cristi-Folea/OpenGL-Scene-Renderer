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

// Faruri in coordonatele locale ale masinii.
#define HEADLIGHT_OFFSET_X 0.69
#define HEADLIGHT_HEIGHT 0.75
#define HEADLIGHT_FRONT_Z 2.67
#define BEAM_HALF_SIZE vec2(0.32, 0.16)
#define BEAM_SPREAD vec2(0.37, 0.19)
#define BEAM_DOWN_SLOPE 0.085
#define BEAM_INNER_RADIUS 0.35
#define BEAM_ATTENUATION 0.018
#define BEAM_INTENSITY 2.5
#define WARM_LIGHT_COLOR vec3(1.0, 0.82, 0.52)
#define HEADLIGHT_EMISSION 0.52
#define HEADLIGHT_TEXTURE_GAIN 2.0
#define TAILLIGHT_COLOR vec3(1.0, 0.028, 0.008)
#define TAILLIGHT_EMISSION 0.5

// Restaurant in coordonate globale.
#define ENTRANCE_LIGHT_POSITION vec3(47.4, 2.5, 24.9)
#define ENTRANCE_INTENSITY 1.8
#define ENTRANCE_ATTENUATION 0.12
#define ENTRANCE_EMISSION 0.85
#define SIGN_MIN_HEIGHT 11.0
#define SIGN_COLOR vec3(1.0, 0.32, 0.05)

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
uniform float nightLights;
uniform mat4 worldToCar;
uniform bool carLamp;
uniform bool entrance;
uniform bool signPanel;

// Two beams in car coordinates, so the headlights turn with the model.
float headlight(vec3 position, float x) {
    vec3 beam = position - vec3(x, HEADLIGHT_HEIGHT, HEADLIGHT_FRONT_Z);
    if (beam.z <= 0.0) return 0.0;
    vec2 spread = BEAM_HALF_SIZE + beam.z * BEAM_SPREAD;
    vec2 offset = (beam.xy + vec2(0.0, beam.z * BEAM_DOWN_SLOPE)) / spread;
    float cone = 1.0 - smoothstep(BEAM_INNER_RADIUS, 1.0, length(offset));
    return cone / (1.0 + BEAM_ATTENUATION * beam.z * beam.z);
}

vec3 localLights(vec3 base) {
    vec3 p = (worldToCar * worldPosition).xyz;
    vec3 warm = WARM_LIGHT_COLOR;
    float beams = headlight(p, -HEADLIGHT_OFFSET_X) + headlight(p, HEADLIGHT_OFFSET_X);
    vec3 light = BEAM_INTENSITY * beams * warm * base;
    if (carLamp) {
        if (p.z > 0.0)
            light += warm * (HEADLIGHT_EMISSION + base * HEADLIGHT_TEXTURE_GAIN);
        else
            light += TAILLIGHT_COLOR * (TAILLIGHT_EMISSION + base.r);
    }

    // Entrance and roadside sign in the restaurant model.
    vec3 delta = worldPosition.xyz - ENTRANCE_LIGHT_POSITION;
    light += base * warm * ENTRANCE_INTENSITY / (1.0 + ENTRANCE_ATTENUATION * dot(delta, delta));
    if (entrance) light += warm * ENTRANCE_EMISSION;
    if (signPanel && worldPosition.y > SIGN_MIN_HEIGHT) light += SIGN_COLOR;
    return light;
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
    if (nightLights > 0.0)
        color += nightLights * localLights(base);
    if (showCascades)
        color = mix(color, cascadeColors[layer], CASCADE_TINT);
    fColor = vec4(color, 1.0);
}
