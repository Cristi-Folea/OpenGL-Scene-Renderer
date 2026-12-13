#version 410 core
in vec2 fTexCoords;
uniform sampler2D diffuseTexture;
uniform float alphaCutoff;

void main()
{
    if (texture(diffuseTexture, fTexCoords).a < alphaCutoff) discard;
}
