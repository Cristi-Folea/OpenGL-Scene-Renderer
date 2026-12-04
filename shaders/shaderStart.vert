#version 410 core

layout(location=0) in vec3 vPosition;
layout(location=1) in vec3 vNormal;
layout(location=2) in vec2 vTexCoords;

out vec3 fNormal;
out vec4 fPosEye;
out vec2 fTexCoords;

// Removed by cascaded:
//out vec4 fragPosLightSpace;

//Cascaded:
out vec3 fPosWorld;

uniform mat4 model;
uniform mat4 view;
uniform mat4 projection;
uniform	mat3 normalMatrix;
// Cascaded removed:
//uniform mat4 lightSpaceTrMatrix;

void main() 
{
	//compute eye space coordinates
	fPosEye = view * model * vec4(vPosition, 1.0f);
	fNormal = normalize(normalMatrix * vNormal);
	fTexCoords = vTexCoords;

	fPosWorld = vec3(model * vec4(vPosition, 1.0));
	gl_Position = projection * view * model * vec4(vPosition, 1.0f);

	// Removed by Cascaded:
    // fragPosLightSpace = lightSpaceTrMatrix * model * vec4(vPosition, 1.0f);
}
