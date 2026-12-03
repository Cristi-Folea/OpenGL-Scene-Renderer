#version 100
layout(location=0) in vec3 vPosition;
layout(location=1) in vec3 vNormal;
layout(location=2) in vec2 vTexCoords;

out vec3 fNormal;
out vec4 fPosEye;
out vec2 fTexCoords;

out vec4 fragPosLightSpace;

uniform mat4 model;
uniform mat4 view;
uniform mat4 projection;
uniform	mat3 normalMatrix;

uniform mat4 lightSpaceTrMatrix;


void main() {

    // Animaatie doar la nodurile de sus
    if (vPosition.y < 0.1){
        if (vPosition.y > 0.9){
            //animation for world space
        }


    }

    fPosEye = view * model * vec4(vPosition, 1.0);



}