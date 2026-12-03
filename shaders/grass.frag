#version 330 core

in vec3 vLocalPos;
in vec3 vWorldNormal;
in float vLayerRatio;

out vec4 fColor;

uniform vec3 lightDir;   // Normalized direction toward the light
uniform float density;   // e.g., 60.0 (higher = thinner, denser blades)

// Deterministic 3D hash returning [0.0, 1.0]
float hash13(vec3 p3) {
    p3 = fract(p3 * 0.1031);
    p3 += dot(p3, p3.zyx + 31.32);
    return fract((p3.x + p3.y) * p3.z);
}

void main() {
    // Layer 0 acts as the solid soil/undercoat base
    if (vLayerRatio > 0.0) {
        vec3 gridPos = vLocalPos * density;
        vec3 cellId = floor(gridPos);
        vec3 cellOffset = fract(gridPos) - 0.5;

        float maxBladeHeight = hash13(cellId);
        // Taper the blade radius into a point as it rises
        float radius = 0.45 * (1.0 - (vLayerRatio / max(maxBladeHeight, 0.01)));

        if (vLayerRatio > 0.0) {
            vec2 gridPos = vLocalPos.xz * density;
            vec2 cellId = floor(gridPos);
            vec2 cellOffset = fract(gridPos) - 0.5;

            float maxBladeHeight = 0.35 + 0.65 * hash13(vec3(cellId, 1.0));
            if (vLayerRatio > maxBladeHeight) {
                discard;
            }

            float angle = hash13(vec3(cellId, 2.0)) * 6.2831853;
            vec2 axis = vec2(cos(angle), sin(angle));
            vec2 side = vec2(-axis.y, axis.x);

            vec2 jitter = (
            vec2(
            hash13(vec3(cellId, 3.0)),
            hash13(vec3(cellId, 4.0))
            ) - 0.5
            ) * 0.5;

            vec2 offset = cellOffset - jitter;
            float along = dot(offset, axis);
            float across = dot(offset, side);

            float heightRatio = vLayerRatio / maxBladeHeight;
            float taper = 1.0 - heightRatio;
            float halfLength = mix(0.12, 0.38, taper);
            float halfWidth = mix(0.015, 0.10, taper);
            float centerShift = heightRatio * 0.08;

            float endTaper = 1.0 - abs(along - centerShift) / halfLength;
            float localHalfWidth = halfWidth * clamp(endTaper * 2.0, 0.0, 1.0);

            if (abs(along - centerShift) > halfLength ||
            abs(across) > localHalfWidth) {
                discard;
            }
        }
    }

    // Color gradient from dark soil/root to bright tip
    vec3 rootColor = vec3(0.06, 0.16, 0.04);
    vec3 tipColor  = vec3(0.28, 0.58, 0.14);
    vec3 albedo = mix(rootColor, tipColor, vLayerRatio);

    // Basic directional diffuse + ambient lighting
    vec3 norm = normalize(vWorldNormal);
    float diff = max(dot(norm, normalize(lightDir)), 0.0);
    vec3 lighting = vec3(0.35) + vec3(0.75) * diff;

    fColor = vec4(albedo * lighting, 1.0);
}