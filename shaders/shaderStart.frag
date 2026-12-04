#version 410 core



in vec3 fNormal;
in vec4 fPosEye;
in vec2 fTexCoords;
in vec3 fPosWorld;

out vec4 fColor;

//lighting
const int CASCADE_COUNT = 4;
const int MAX_DIRECTIONAL_LIGHTS = 4;
uniform vec3 lightDirs[MAX_DIRECTIONAL_LIGHTS];
uniform vec3 lightColors[MAX_DIRECTIONAL_LIGHTS];
uniform mat4 lightSpaceTrMatrices[MAX_DIRECTIONAL_LIGHTS * CASCADE_COUNT];
uniform float cascadePlaneDistances[CASCADE_COUNT];
uniform float cascadeBlendWidths[CASCADE_COUNT];
uniform int directionalLightCount;
uniform int showCascadeColors;
uniform int isInstancedGrass;

//texture
uniform sampler2D diffuseTexture;
uniform sampler2D specularTexture;

uniform sampler2DArray shadowMap;

float ambientStrength = 0.2f;
float specularStrength = 0.5f;
float shininess = 32.0f;

void computeLightComponents(vec3 lightDir, vec3 lightColor, out vec3 ambient, out vec3 diffuse, out vec3 specular)
{
	vec3 cameraPosEye = vec3(0.0f);//in eye coordinates, the viewer is situated at the origin

	//transform normal
	vec3 normalEye = normalize(fNormal);

	//compute light direction
	vec3 lightDirN = normalize(lightDir);

	//compute view direction 
	vec3 viewDirN = normalize(cameraPosEye - fPosEye.xyz);

	//compute ambient light
	ambient = ambientStrength * lightColor;

	//compute diffuse light
	diffuse = max(dot(normalEye, lightDirN), 0.0f) * lightColor;

	//compute specular light
	vec3 halfVector = normalize(lightDirN + viewDirN);
	float specCoeff = pow(max(dot(normalEye, halfVector), 0.0f), shininess);
	specular = specularStrength * specCoeff * lightColor;
}

int getCascadeIndex(float viewDepth)
{
	for (int cascade = 0; cascade < CASCADE_COUNT; cascade++) {
		if (viewDepth <= cascadePlaneDistances[cascade])
			return cascade;
	}
	return -1;
}

float computeShadow(int lightIndex, int cascadeIndex)
{
	if (cascadeIndex < 0)
		return 0.0f;

	int matrixIndex = lightIndex * CASCADE_COUNT + cascadeIndex;
	vec4 fragPosLightSpace = lightSpaceTrMatrices[matrixIndex] * vec4(fPosWorld, 1.0f);
	float bias = 0.0005f;
	vec3 normalizedCoords = fragPosLightSpace.xyz / fragPosLightSpace.w;
	normalizedCoords = normalizedCoords * 0.5 + 0.5;

	if (normalizedCoords.x < 0.0f || normalizedCoords.x > 1.0f ||
		normalizedCoords.y < 0.0f || normalizedCoords.y > 1.0f ||
		normalizedCoords.z < 0.0f || normalizedCoords.z > 1.0f)
		return 0.0f;

	int layer = matrixIndex;
	float closestDepth = texture(shadowMap, vec3(normalizedCoords.xy, float(layer))).r;
	float currentDepth = normalizedCoords.z;
	float shadow = currentDepth - bias > closestDepth ? 1.0 : 0.0;
	return shadow;
}

float computeBlendedShadow(int lightIndex, int cascadeIndex, float viewDepth)
{
	if (cascadeIndex < 0)
		return 0.0f;

	float shadow = computeShadow(lightIndex, cascadeIndex);

	if (cascadeIndex < CASCADE_COUNT - 1) {
		float splitDistance = cascadePlaneDistances[cascadeIndex];
		float blendWidth = cascadeBlendWidths[cascadeIndex];
		float blendStart = splitDistance - blendWidth;
		if (viewDepth >= blendStart) {
			float nextShadow = computeShadow(lightIndex, cascadeIndex + 1);
			float blendAmount = smoothstep(
				blendStart,
				splitDistance + blendWidth,
				viewDepth);
			shadow = mix(shadow, nextShadow, blendAmount);
		}
	}

	if (cascadeIndex > 0) {
		int previousCascade = cascadeIndex - 1;
		float splitDistance = cascadePlaneDistances[previousCascade];
		float blendWidth = cascadeBlendWidths[previousCascade];
		float blendEnd = splitDistance + blendWidth;
		if (viewDepth <= blendEnd) {
			float previousShadow = computeShadow(lightIndex, previousCascade);
			float blendAmount = smoothstep(
				splitDistance - blendWidth,
				blendEnd,
				viewDepth);
			shadow = mix(previousShadow, shadow, blendAmount);
		}
	}

	return shadow;
}

void main() 
{
	vec4 texel = texture(diffuseTexture, fTexCoords);
	if(texel.a < 0.5) discard;
	if (isInstancedGrass == 1) {
		vec3 baseColor = vec3(0.08f, 0.22f, 0.025f);
		vec3 tipColor = vec3(0.30f, 0.52f, 0.08f);
		texel.rgb = mix(baseColor, tipColor, smoothstep(0.0f, 1.0f, fTexCoords.y));
	}

	float viewDepth = -fPosEye.z;
	int cascadeIndex = getCascadeIndex(viewDepth);
	vec3 color = vec3(0.0f);

	for (int lightIndex = 0; lightIndex < directionalLightCount; lightIndex++) {
		vec3 ambient;
		vec3 diffuse;
		vec3 specular;
		computeLightComponents(lightDirs[lightIndex], lightColors[lightIndex], ambient, diffuse, specular);
		float shadow = computeBlendedShadow(lightIndex, cascadeIndex, viewDepth);

		ambient *= texel.rgb;
		diffuse *= texel.rgb;
		specular *= texel.rgb;
		color += ambient + (1.0f - shadow) * (diffuse + specular);
	}

	if (showCascadeColors == 1) {
		int colorCascade = cascadeIndex < 0 ? CASCADE_COUNT - 1 : cascadeIndex;
		vec3 cascadeColors[CASCADE_COUNT] = vec3[](
			vec3(1.0f, 0.55f, 0.55f),
			vec3(0.55f, 1.0f, 0.55f),
			vec3(0.55f, 0.65f, 1.0f),
			vec3(1.0f, 0.9f, 0.5f));
		color *= cascadeColors[colorCascade];
	}

	fColor = vec4(min(color, 1.0f), 1.0f);
}
