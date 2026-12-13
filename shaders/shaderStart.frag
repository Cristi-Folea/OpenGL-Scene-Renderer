#version 410 core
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
uniform mat4 lightMatrices[4];
uniform float cascadeEnd[4];
uniform float depthPerTexel[4];
uniform bool showCascades;

const vec3 cascadeColors[4] = vec3[4](
    vec3(1.0, 0.1, 0.1), vec3(0.1, 1.0, 0.1),
    vec3(0.1, 0.3, 1.0), vec3(1.0, 0.8, 0.1)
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
    vec3 beam = position - vec3(x, 0.75, 2.67);
    if (beam.z <= 0.0) return 0.0;
    vec2 spread = vec2(0.32, 0.16) + beam.z * vec2(0.37, 0.19);
    vec2 offset = (beam.xy + vec2(0.0, beam.z * 0.085)) / spread;
    float cone = 1.0 - smoothstep(0.35, 1.0, length(offset));
    return cone / (1.0 + 0.018 * beam.z * beam.z);
}

vec3 localLights(vec3 base) {
    vec3 p = (worldToCar * worldPosition).xyz;
    vec3 warm = vec3(1.0, 0.82, 0.52);
    float beams = headlight(p, -0.69) + headlight(p, 0.69);
    vec3 light = 2.5 * beams * warm * base;
    if (carLamp) {
        if (p.z > 0.0)
            light += warm * (0.52 + base * 2.0);
        else
            light += vec3(1.0, 0.028, 0.008) * (0.5 + base.r);
    }

    // Entrance and roadside sign in the restaurant model.
    vec3 delta = worldPosition.xyz - vec3(47.4, 2.5, 24.9);
    light += base * warm * 1.8 / (1.0 + 0.12 * dot(delta, delta));
    if (entrance) light += warm * 0.85;
    if (signPanel && worldPosition.y > 11.0) light += vec3(1.0, 0.32, 0.05);
    return light;
}

float sampleShadow(int layer, float diffuse)
{
    vec4 clip = lightMatrices[layer] * worldPosition;
    vec3 uv = clip.xyz / clip.w * 0.5 + 0.5;
    if (any(lessThan(uv, vec3(0))) || any(greaterThan(uv, vec3(1))))
        return 0.0;

    // Scale the bias by the surface slope and the cascade's texel size.
    float slope = sqrt(max(1.0 - diffuse * diffuse, 0.0)) / max(diffuse, 0.1);
    float bias = depthPerTexel[layer] * clamp(1.5 * slope, 0.15, 4.0);
    vec2 texel = 1.0 / vec2(textureSize(shadowMap, 0).xy);
    float shadow = 0.0;
    for (int x = -1; x <= 1; x++) {
        for (int y = -1; y <= 1; y++) {
            vec2 offset = vec2(x, y) * texel;
            float depth = texture(shadowMap, vec3(uv.xy + offset, layer)).r;
            if (uv.z - bias > depth)
                shadow += 1.0;
        }
    }
    return shadow / 9.0;
}

void main()
{
    vec4 texel = texture(diffuseTexture, fTexCoords);
    if (texel.a < 0.5) discard;

    vec3 base = materialDiffuse * texel.rgb;
    vec3 specular = materialSpecular * texture(specularTexture, fTexCoords).rgb;
    vec3 emission = materialEmission * texture(emissionTexture, fTexCoords).rgb;

    vec3 N = normalize(fNormal);
    vec3 L = normalize(lightDir);
    vec3 V = normalize(-fPosEye.xyz);
    vec3 H = normalize(L + V);
    float diffuse = max(dot(N, L), 0.0);
    float highlight = diffuse > 0.0
        ? pow(max(dot(N, H), 0.0), max(shininess, 1.0)) : 0.0;

    float distanceEye = -fPosEye.z;
    int layer = 0;
    while (layer < 3 && distanceEye > cascadeEnd[layer])
        layer++;

    float shadow = sampleShadow(layer, diffuse);
    float end = cascadeEnd[layer];
    if (layer < 3 && distanceEye > 0.9 * end) {
        float blend = smoothstep(0.9 * end, end, distanceEye);
        shadow = mix(shadow, sampleShadow(layer + 1, diffuse), blend);
    }

    vec3 ambient = ambientColor * materialAmbient * base;
    vec3 direct = diffuse * base + highlight * specular;
    vec3 color = ambient + lightColor * (1.0 - shadow) * direct + emission;
    if (nightLights > 0.0)
        color += nightLights * localLights(base);
    if (showCascades)
        color = mix(color, cascadeColors[layer], 0.15);
    fColor = vec4(color, 1.0);
}
