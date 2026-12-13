#version 410 core

in vec2 fTexCoords;
in vec3 worldPos;
uniform sampler2D diffuseTexture;
uniform float alphaCutoff;
uniform vec3 lightPosition;
uniform float farPlane;

void main() {
    if (texture(diffuseTexture, fTexCoords).a < alphaCutoff) discard;
    gl_FragDepth = length(worldPos - lightPosition) / farPlane;
}
