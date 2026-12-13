#version 410 core

#define SKY_POSITION_LOCATION 0

layout(location = SKY_POSITION_LOCATION) in vec3 position;
out vec3 direction;

uniform mat4 view;
uniform mat4 projection;

void main() {
    direction = position;
    vec4 clip = projection * view * vec4(position, 1.0);

    // Dupa impartirea la w, adancimea cerului va fi 1.
    gl_Position = vec4(clip.x, clip.y, clip.w, clip.w);
}
