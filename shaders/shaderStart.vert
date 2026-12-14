#version 410 core

layout(location = 0) in vec3 vPosition;
layout(location = 1) in vec3 vNormal;
layout(location = 2) in vec2 vTexCoords;
uniform bool isGrass;
uniform float time;

uniform mat4 model, view, projection;
const int cascadeCount = 4;
uniform mat4 lightSpaceTrMatrix[cascadeCount];
out vec4 fragPosLightSpace[cascadeCount];

out vec3 modelPosition, worldNormal;
out vec4 worldPosition;
out vec2 uv;
out float viewDepth;

// Directia tangentiala se inverseaza cand schimbam semnul lui spin.
vec2 vortex(vec2 offset, float spin) {
    float r = length(offset);
    vec2 tangent = vec2(-offset.y, offset.x) / max(r, 1.0);
    float strength = smoothstep(0.0, 7.0, r) * (1.0 - smoothstep(9.0, 38.0, r));
    return spin * strength * tangent;
}

void main() {
    modelPosition = vPosition;
    uv = vTexCoords;

    if (isGrass) {
        float angle = uv.x * 6.283185;
        vec2 dir = vec2(cos(angle), sin(angle));
        bool tip = gl_VertexID == 2;
        float width = gl_VertexID == 0 ? -0.12 : 0.12;
        if (tip) {
            vec2 p = vPosition.xz;
            vec2 center = vec2(48.0 * sin(time * 0.38), 35.0 + 30.0 * cos(time * 0.51));
            vec2 wind = vortex(p - center, 1.0) + vortex(p + center, -1.0);
            wind += vec2(0.16, 0.08) * sin(2.0 * time + dot(p, vec2(0.17, 0.11)));
            float height = 0.55 + 0.65 * uv.y;
            vec2 lean = 0.22 * vec2(-dir.y, dir.x) + height * wind;
            modelPosition += normalize(vec3(lean.x, height, lean.y)) * length(vec2(height, 0.22));
        } else {
            modelPosition.xz += width * dir;
            modelPosition.y -= 0.06;
        }
        uv.x = tip ? 1.0 : 0.0;
    }
    worldPosition = model * vec4(modelPosition, 1.0);
    for (int i = 0; i < cascadeCount; i++)
        fragPosLightSpace[i] = lightSpaceTrMatrix[i] * worldPosition;

    worldNormal = mat3(model) * vNormal;
    vec4 eye = view * worldPosition;
    viewDepth = -eye.z;
    gl_Position = projection * eye;
}
