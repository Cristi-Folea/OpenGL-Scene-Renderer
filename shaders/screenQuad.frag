#version 410 core

in vec2 fTexCoords;

out vec4 fColor;

uniform sampler2DArray depthMap;
uniform int layer;

void main() 
{    
    fColor = vec4(vec3(texture(depthMap, vec3(fTexCoords, layer)).r), 1.0f);
}
