#version 410 core
in vec3 fNormal;
in vec4 fPosEye;
in vec2 fTexCoords;
in vec4 worldPosition;

out vec4 fColor;

//lighting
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

    vec3 ambient = 0.2 * materialAmbient * base;
    vec3 direct = diffuse * base + highlight * specular;
    vec3 color = lightColor * (ambient + (1.0 - shadow) * direct) + emission;
    if (showCascades)
        color = mix(color, cascadeColors[layer], 0.15);
    fColor = vec4(color, 1.0);
}
