#version 410 core

layout(location=0) in vec3 vPosition;
layout(location=1) in vec3 vNormal;
layout(location=2) in vec2 vTexCoords;
layout(location=3) in vec4 grassPositionYaw;
layout(location=4) in vec2 grassHeightPhase;

out vec3 fNormal;
out vec4 fPosEye;
out vec2 fTexCoords;
out vec3 fPosWorld;

uniform mat4 model;
uniform mat4 view;
uniform mat4 projection;
uniform	mat3 normalMatrix;
uniform int isInstancedGrass;
uniform float time;
uniform float timeScale;
uniform float windStrength;

vec3 rotateGrassVector(vec3 value, float yaw)
{
	float cosine = cos(yaw);
	float sine = sin(yaw);
	return vec3(
		cosine * value.x + sine * value.z,
		value.y,
		-sine * value.x + cosine * value.z);
}

void main() 
{
	vec4 positionWorld;
	vec3 normalWorld;
	if (isInstancedGrass == 1) {
		vec3 bladePosition = rotateGrassVector(vPosition, grassPositionYaw.w) * grassHeightPhase.x;
		float bladeTip = max(vPosition.y, 0.0f);
		float windPhase = time * timeScale + grassHeightPhase.y +
			dot(grassPositionYaw.xz, vec2(0.025f, 0.018f));
		float bend = sin(windPhase) * windStrength * bladeTip * bladeTip;
		vec3 windOffset = vec3(bend, 0.0f, bend * 0.35f);
		positionWorld = vec4(grassPositionYaw.xyz + bladePosition + windOffset, 1.0f);
		normalWorld = rotateGrassVector(vNormal, grassPositionYaw.w);
	}
	else {
		positionWorld = model * vec4(vPosition, 1.0f);
		normalWorld = mat3(model) * vNormal;
	}

	fPosEye = view * positionWorld;
	fPosWorld = positionWorld.xyz;
	fNormal = normalize(normalMatrix * normalWorld);
	fTexCoords = vTexCoords;
	gl_Position = projection * fPosEye;
}
