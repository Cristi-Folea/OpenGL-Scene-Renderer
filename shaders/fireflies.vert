#version 410 core

#define FIELD_CENTER vec3(0.0, 7.0, 100.0)
#define FIELD_RADIUS 62.0
#define FIELD_HEIGHT 9.0
#define GOLDEN_ANGLE 2.39996
#define RADIAL_STEP 0.618034
#define HEIGHT_STEP 0.414214
#define WIND_SPEED 0.65
#define DRIFT 2.0
#define FLASH_SPEED 1.8
#define SIZE_AT_UNIT_DISTANCE 300.0
#define MIN_SIZE_PX 3.0
#define MAX_SIZE_PX 22.0
#define FADE_START 55.0
#define FADE_END 105.0

uniform mat4 view;
uniform mat4 projection;
uniform float time;
uniform float sceneScale;
uniform float brightness;
out float intensity;

void main() {
    // Fiecare punct are o pozitie si o faza proprie.
    float id = float(gl_VertexID);
    float angle = id * GOLDEN_ANGLE;
    float radius = FIELD_RADIUS * sqrt(fract(id * RADIAL_STEP));
    float height = FIELD_HEIGHT * fract(id * HEIGHT_STEP);
    vec3 position = FIELD_CENTER + vec3(radius * cos(angle), height, radius * sin(angle));

    float phase = time * WIND_SPEED + id;
    position += DRIFT * vec3(sin(phase), cos(phase + angle), sin(phase + angle));

    vec4 eye = view * vec4(position * sceneScale, 1.0);
    float distanceToEye = max(length(eye.xyz), 1.0);
    gl_Position = projection * eye;
    gl_PointSize = clamp(SIZE_AT_UNIT_DISTANCE / distanceToEye, MIN_SIZE_PX, MAX_SIZE_PX);

    float pulse = 0.5 + 0.5 * sin(time * FLASH_SPEED + angle);
    intensity = brightness * pulse * (1.0 - smoothstep(FADE_START, FADE_END, distanceToEye));
}
