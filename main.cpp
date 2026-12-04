//
//  main.cpp
//  OpenGL Advances Lighting
//
//  Created by CGIS on 28/11/16.
//  Copyright � 2016 CGIS. All rights reserved.
//

#if defined (__APPLE__)
    #define GLFW_INCLUDE_GLCOREARB
    #define GL_SILENCE_DEPRECATION
#else
    #define GLEW_STATIC
    #include <GL/glew.h>
#endif

#define OBJECTS_PATH "../objects/"
#define SHADERS_PATH "../shaders/"

#include <GLFW/glfw3.h>

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/matrix_inverse.hpp>
#include <glm/gtc/type_ptr.hpp>

#include "Shader.hpp"
#include "Model3D.hpp"
#include "Camera.hpp"

#include <iostream>

// WINDOW:
int glWindowWidth = 800;
int glWindowHeight = 600;
int retina_width, retina_height;
GLFWwindow* glWindow = NULL;

glm::mat4 model;
GLuint modelLoc;
glm::mat4 view;
GLuint viewLoc;

glm::mat4 projection;
GLuint projectionLoc;

glm::mat3 normalMatrix;
GLuint normalMatrixLoc;

glm::mat4 lightRotation;
glm::vec3 lightDir;
GLuint lightDirLoc;
glm::vec3 lightColor;
GLuint lightColorLoc;

float angleY = 1.5f;

// RENDERER:
bool wireframeMode = false;

// CAMERA:
gps::Camera myCamera(
				glm::vec3(0.0f, 2.0f, 5.5f),
				glm::vec3(0.0f, 0.0f, 0.0f),
				glm::vec3(0.0f, 1.0f, 0.0f));
#define INITIAL_CAMERA_SPEED 100.0f


// TIMP:
float deltaTime = 0.0f;
float lastFrame = 0.0f;

//  MOUSE:
// Pune in centru mouse-ul la inceput de aplicatie
float lastX = glWindowWidth / 2.0f;
float lastY = glWindowHeight / 2.0f;
bool firstMouse = true;

// KEYBOARD:
bool pressedKeys[1024];

// OBJECTS:
GLfloat lightAngle;

gps::Model3D nanosuit;
gps::Model3D ground;
gps::Model3D lightCube;
gps::Model3D screenQuad;
//gps::Model3D sphere;
//gps::Model3D teren;
// gps::Model3D oras;

gps::Shader myCustomShader;
gps::Shader lightShader;
gps::Shader screenQuadShader;
gps::Shader depthMapShader;
gps::Shader depthMapShaderCascade;

// SHADOWS:
GLuint shadowMapFBO;
GLuint depthMapTexture;

const unsigned int SHADOW_RESOLUTION = 2048;
bool showDepthMap;

// CASCADES:
std::vector<float> shadowCascadeLevels{5.0f, 20.0f, 50.0f, 100.0f};
GLuint shadowMapCascadeFBO;
GLuint depthMapTextureCascade;
GLuint shadowCascadeTexture;
GLuint lightSpaceMatricesUBO;
bool isCascadeView = false;


GLenum glCheckError_(const char *file, int line) {
	GLenum errorCode;
	while ((errorCode = glGetError()) != GL_NO_ERROR)
	{
		std::string error;
		switch (errorCode)
		{
		case GL_INVALID_ENUM:                  error = "INVALID_ENUM"; break;
		case GL_INVALID_VALUE:                 error = "INVALID_VALUE"; break;
		case GL_INVALID_OPERATION:             error = "INVALID_OPERATION"; break;
		case GL_OUT_OF_MEMORY:                 error = "OUT_OF_MEMORY"; break;
		case GL_INVALID_FRAMEBUFFER_OPERATION: error = "INVALID_FRAMEBUFFER_OPERATION"; break;
		}
		std::cout << error << " | " << file << " (" << line << ")" << std::endl;
	}
	return errorCode;
}
#define glCheckError() glCheckError_(__FILE__, __LINE__)

void frameBufferResizeCallback(GLFWwindow* window, int width, int height) {

	glViewport(0,0,width,height);
	retina_width = width;
	retina_height = height;

	projection = myCamera.getProjectionMatrix((float)retina_width / (float)retina_height);
	myCustomShader.useShaderProgram();
	glUniformMatrix4fv(glGetUniformLocation(myCustomShader.shaderProgram, "projection"),1, GL_FALSE, glm::value_ptr(projection));

	lightShader.useShaderProgram();
	glUniformMatrix4fv(glGetUniformLocation(lightShader.shaderProgram, "projection"), 1, GL_FALSE, glm::value_ptr(projection));

}

void keyboardCallback(GLFWwindow* window, int key, int scancode, int action, int mode) {
	if (key == GLFW_KEY_ESCAPE && action == GLFW_PRESS)
		glfwSetWindowShouldClose(window, GL_TRUE);

	if ( key == GLFW_KEY_N && action == GLFW_PRESS)
		isCascadeView = !isCascadeView;

	if (key == GLFW_KEY_M && action == GLFW_PRESS)
		showDepthMap = !showDepthMap;

	if (key == GLFW_KEY_I && action == GLFW_PRESS)
		wireframeMode = !wireframeMode;
	if (key == GLFW_KEY_LEFT_SHIFT) {
		if (action == GLFW_PRESS)
			myCamera.speed= 2 * INITIAL_CAMERA_SPEED;
		else
			myCamera.speed = INITIAL_CAMERA_SPEED;
	}

	if (key >= 0 && key < 1024)
	{
		if (action == GLFW_PRESS)
			pressedKeys[key] = true;
		else if (action == GLFW_RELEASE)
			pressedKeys[key] = false;
	}


}

void mouseCallback(GLFWwindow* window, double xpos, double ypos) {

	if (firstMouse) {
		lastX = xpos;
		lastY = ypos;
		firstMouse = false;
	}

	float xoffset = xpos - lastX;
	float yoffset = lastY - ypos;

	lastX = xpos;
	lastY = ypos;

	const float sensitivity = 0.05f;
	xoffset *= sensitivity;
	yoffset *= sensitivity;

	myCamera.rotate(xoffset,yoffset);

}

void scrollBack(GLFWwindow* window, double xoffset, double yoffset) {
	auto fov = myCamera.fov;
	fov -= (float)yoffset;
	if (fov < 1.0f)
		fov = 1.0f;
	if (fov > 90.0f)
		fov = 90.0f;
	myCamera.fov = fov;
	projection = myCamera.getProjectionMatrix((float)retina_width / (float)retina_height);
	// Custom Shader
	myCustomShader.useShaderProgram();
	projectionLoc = glGetUniformLocation(myCustomShader.shaderProgram, "projection");
	glUniformMatrix4fv(projectionLoc, 1, GL_FALSE, glm::value_ptr(projection));

	lightShader.useShaderProgram();
	glUniformMatrix4fv(glGetUniformLocation(lightShader.shaderProgram, "projection"), 1, GL_FALSE, glm::value_ptr(projection));



}

void processMovement()
{
	if (pressedKeys[GLFW_KEY_Q]) {
		angleY -= 1.0f;		
	}

	if (pressedKeys[GLFW_KEY_E]) {
		angleY += 1.0f;		
	}

	if (pressedKeys[GLFW_KEY_J]) {
		lightAngle -= 1.0f;		
	}

	if (pressedKeys[GLFW_KEY_L]) {
		lightAngle += 1.0f;
	}

	if (pressedKeys[GLFW_KEY_W]) {
		myCamera.move(gps::MOVE_FORWARD);
	}

	if (pressedKeys[GLFW_KEY_S]) {
		myCamera.move(gps::MOVE_BACKWARD);
	}

	if (pressedKeys[GLFW_KEY_A]) {
		myCamera.move(gps::MOVE_LEFT);
	}

	if (pressedKeys[GLFW_KEY_D]) {
		myCamera.move(gps::MOVE_RIGHT);
	}
	if (pressedKeys[GLFW_KEY_SPACE]) {
		myCamera.move(gps::MOVE_UP);
	}
	if (pressedKeys[GLFW_KEY_LEFT_CONTROL]) {
		myCamera.move(gps::MOVE_DOWN);
	}

	myCamera.update(deltaTime);
}

bool initOpenGLWindow()
{
	if (!glfwInit()) {
		fprintf(stderr, "ERROR: could not start GLFW3\n");
		return false;
	}

	glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 4);
	glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 1);
	glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GL_TRUE);
	glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
    
    
    //window scaling for HiDPI displays
    glfwWindowHint(GLFW_SCALE_TO_MONITOR, GLFW_TRUE);

    //for sRBG framebuffer
    glfwWindowHint(GLFW_SRGB_CAPABLE, GLFW_TRUE);

    //for antialising
    glfwWindowHint(GLFW_SAMPLES, 4);

	glWindow = glfwCreateWindow(glWindowWidth, glWindowHeight, "OpenGL Shader Example", NULL, NULL);
	if (!glWindow) {
		fprintf(stderr, "ERROR: could not open window with GLFW3\n");
		glfwTerminate();
		return false;
	}

	glfwSetKeyCallback(glWindow, keyboardCallback);
	glfwSetCursorPosCallback(glWindow, mouseCallback);
	glfwSetInputMode(glWindow, GLFW_CURSOR, GLFW_CURSOR_DISABLED); // asta era dezactivat
	glfwSetScrollCallback(glWindow, scrollBack);

	glfwSetFramebufferSizeCallback(glWindow, frameBufferResizeCallback);
	glfwMakeContextCurrent(glWindow);

	glfwSwapInterval(1);

#if not defined (__APPLE__)
    // start GLEW extension handler
    glewExperimental = GL_TRUE;
    glewInit();
#endif

	// get version info
	const GLubyte* renderer = glGetString(GL_RENDERER); // get renderer string
	const GLubyte* version = glGetString(GL_VERSION); // version as a string
	printf("Renderer: %s\n", renderer);
	printf("OpenGL version supported %s\n", version);

	//for RETINA display
	glfwGetFramebufferSize(glWindow, &retina_width, &retina_height);

	return true;
}

void initOpenGLState()
{
	glClearColor(0.3f, 0.3f, 0.3f, 1.0f);
	glViewport(0, 0, retina_width, retina_height);

	glEnable(GL_DEPTH_TEST); // enable depth-testing
	glDepthFunc(GL_LESS); // depth-testing interprets a smaller value as "closer"
	glEnable(GL_CULL_FACE); // cull face
	glCullFace(GL_BACK); // cull back face
	glFrontFace(GL_CCW); // GL_CCW for counter clock-wise

	glEnable(GL_FRAMEBUFFER_SRGB);
}

void initObjects() {
	nanosuit.LoadModel(OBJECTS_PATH "nanosuit/nanosuit.obj");
	ground.LoadModel(OBJECTS_PATH "ground/ground.obj");
	lightCube.LoadModel(OBJECTS_PATH "cube/cube.obj");
	screenQuad.LoadModel(OBJECTS_PATH "quad/quad.obj");
	//sphere.LoadModel(OBJECTS_PATH "sphere/sphere.obj");
	// teren.LoadModel(OBJECTS_PATH "teren/teren.obj");
	// oras.LoadModel(OBJECTS_PATH "oras/oras.obj");
}

void initShaders() {
	myCustomShader.loadShader(SHADERS_PATH "shaderStart.vert", SHADERS_PATH "shaderStart.frag");
	myCustomShader.useShaderProgram();
	lightShader.loadShader(SHADERS_PATH "lightCube.vert", SHADERS_PATH "lightCube.frag");
	lightShader.useShaderProgram();
	screenQuadShader.loadShader( SHADERS_PATH "screenQuad.vert",  SHADERS_PATH "screenQuad.frag");
	screenQuadShader.useShaderProgram();
	depthMapShader.loadShader(SHADERS_PATH "depthMap.vert", SHADERS_PATH "depthMap.frag");
	depthMapShader.useShaderProgram();
	depthMapShaderCascade.loadShader(SHADERS_PATH "depthMapCascade.vert", SHADERS_PATH "depthMapCascade.geom", SHADERS_PATH "depthMapCascade.frag");

}

void initUniforms() {
	myCustomShader.useShaderProgram();

	model = glm::mat4(1.0f);
	modelLoc = glGetUniformLocation(myCustomShader.shaderProgram, "model");
	glUniformMatrix4fv(modelLoc, 1, GL_FALSE, glm::value_ptr(model));

	view = myCamera.getViewMatrix();
	viewLoc = glGetUniformLocation(myCustomShader.shaderProgram, "view");
	glUniformMatrix4fv(viewLoc, 1, GL_FALSE, glm::value_ptr(view));
	
	normalMatrix = glm::mat3(glm::inverseTranspose(view*model));
	normalMatrixLoc = glGetUniformLocation(myCustomShader.shaderProgram, "normalMatrix");
	glUniformMatrix3fv(normalMatrixLoc, 1, GL_FALSE, glm::value_ptr(normalMatrix));
	
	projection = myCamera.getProjectionMatrix((float)retina_width / (float)retina_height);
	projectionLoc = glGetUniformLocation(myCustomShader.shaderProgram, "projection");
	glUniformMatrix4fv(projectionLoc, 1, GL_FALSE, glm::value_ptr(projection));

	//set the light direction (direction towards the light)
	lightDir = glm::vec3(0.0f, 1.0f, 1.0f);
	lightRotation = glm::rotate(glm::mat4(1.0f), glm::radians(lightAngle), glm::vec3(0.0f, 1.0f, 0.0f));
	lightDirLoc = glGetUniformLocation(myCustomShader.shaderProgram, "lightDir");	
	glUniform3fv(lightDirLoc, 1, glm::value_ptr(glm::inverseTranspose(glm::mat3(view * lightRotation)) * lightDir));

	//set light color
	lightColor = glm::vec3(1.0f, 1.0f, 1.0f); //white light
	lightColorLoc = glGetUniformLocation(myCustomShader.shaderProgram, "lightColor");
	glUniform3fv(lightColorLoc, 1, glm::value_ptr(lightColor));

	lightShader.useShaderProgram();
	glUniformMatrix4fv(glGetUniformLocation(lightShader.shaderProgram, "projection"), 1, GL_FALSE, glm::value_ptr(projection));
}

void initFBO() {
	glGenFramebuffers(1, &shadowMapFBO);

	glGenTextures(1, &depthMapTexture);
	glBindTexture(GL_TEXTURE_2D, depthMapTexture);
	glTexImage2D(GL_TEXTURE_2D, 0, GL_DEPTH_COMPONENT, SHADOW_RESOLUTION, SHADOW_RESOLUTION, 0,GL_DEPTH_COMPONENT, GL_FLOAT, NULL);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);

	float borderColor[] = {1.0f, 1.0f, 1.0f, 1.0f};
	glTexParameterfv(GL_TEXTURE_2D, GL_TEXTURE_BORDER_COLOR, borderColor);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_BORDER);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_BORDER);

	// atach:
	glBindFramebuffer(GL_FRAMEBUFFER, shadowMapFBO);
	glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_TEXTURE_2D, depthMapTexture, 0);

	glDrawBuffer(GL_NONE);
	glReadBuffer(GL_NONE);

	glBindFramebuffer(GL_FRAMEBUFFER, 0);

}

void initCascadeFBO() {
	glGenFramebuffers(1, &shadowMapCascadeFBO);
	glGenTextures(1, &depthMapTextureCascade);
	glBindTexture(GL_TEXTURE_2D_ARRAY, depthMapTextureCascade);
	glTexImage3D(GL_TEXTURE_2D_ARRAY, 0, GL_DEPTH_COMPONENT32F, SHADOW_RESOLUTION,SHADOW_RESOLUTION, (int)(shadowCascadeLevels.size()) + 1,0,GL_DEPTH_COMPONENT, GL_FLOAT,nullptr);

	glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
	glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
	glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_BORDER);
	glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_BORDER);

	float borderColor[] = {1.0f, 1.0f, 1.0f, 1.0f};
	glTexParameterfv(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_BORDER_COLOR, borderColor);

	glBindFramebuffer(GL_FRAMEBUFFER, shadowMapCascadeFBO);
	glFramebufferTexture(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, depthMapTextureCascade,0);
	glDrawBuffer(GL_NONE);
	glReadBuffer(GL_NONE);

	int status = glCheckFramebufferStatus(GL_FRAMEBUFFER);
	if (status != GL_FRAMEBUFFER_COMPLETE) {
		std::cout << "ERROR::FRAMEBUFFER:: Framebuffer is not complete" << std::endl;
		throw 0;
	}

	GLuint blockIndex = glGetUniformBlockIndex(depthMapShaderCascade.shaderProgram, "LightSpaceMatrices");
	glUniformBlockBinding(depthMapShaderCascade.shaderProgram, blockIndex,  0);
	glGenBuffers(1, &lightSpaceMatricesUBO);
	glBindBuffer(GL_UNIFORM_BUFFER, lightSpaceMatricesUBO);
	glBufferData(GL_UNIFORM_BUFFER, 5 * sizeof(glm::mat4), nullptr, GL_DYNAMIC_DRAW);
	glBindBufferBase(GL_UNIFORM_BUFFER, 0,lightSpaceMatricesUBO);

	GLuint sceneBlockIndex = glGetUniformBlockIndex(myCustomShader.shaderProgram, "LightSpaceMatrices");
	glUniformBlockBinding(myCustomShader.shaderProgram, sceneBlockIndex, 0);


	glBindFramebuffer(GL_FRAMEBUFFER, 0);
}

glm::mat4 computeLightSpaceTrMatrix() {
	//TODO - Return the light-space transformation matrix
	glm::vec3 lightPostion = lightRotation * glm::vec4(lightDir,1.0f);
	auto lightView = glm::lookAt(lightPostion, glm::vec3(0.0f),glm::vec3(0.0f, 1.0f, 0.0f));
	const GLfloat near_plane = 0.1f, far_plane = 6.0f;

	auto lightProj = glm::ortho(-1.0f, 1.0f, -1.0f, 1.0f, near_plane, far_plane);
	return lightProj * lightView;
}
//https://learnopengl.com/code_viewer_gh.php?code=src/8.guest/2021/2.csm/shadow_mapping.cpp
std::vector<glm::vec4> getFrustumCornersWorldSpace(const glm::mat4& projview)
{
	const auto inv = glm::inverse(projview);

	std::vector<glm::vec4> frustumCorners;
	for (unsigned int x = 0; x < 2; ++x)
	{
		for (unsigned int y = 0; y < 2; ++y)
		{
			for (unsigned int z = 0; z < 2; ++z)
			{
				const glm::vec4 pt = inv * glm::vec4(2.0f * x - 1.0f, 2.0f * y - 1.0f, 2.0f * z - 1.0f, 1.0f);
				frustumCorners.push_back(pt / pt.w);
			}
		}
	}

	return frustumCorners;
}
// glm::mat4 computeLightSpaceMatrix(float nearPlane, float farPlane) {
// 	const auto aspectRatio= (float)retina_width / (float)retina_height;
// 	const auto sliceProjection = glm::perspective(glm::radians(myCamera.fov), aspectRatio, nearPlane,farPlane);
// 	const auto corners = getFrustumCornersWorldSpace(sliceProjection * myCamera.getViewMatrix());
//
// 	glm::vec3 center = glm::vec3(0, 0, 0);
// 	for (const auto& v : corners)
// 	{
// 		center += glm::vec3(v);
// 	}
// 	center /= corners.size();
// 	const glm::vec3 cascadeLightDir =glm::normalize(glm::mat3(lightRotation) * lightDir);
// 	const auto lightView = glm::lookAt(center + cascadeLightDir, center, glm::vec3(0.0f, 1.0f, 0.0f));
//
// 	float minX = std::numeric_limits<float>::max();
// 	float maxX = std::numeric_limits<float>::lowest();
// 	float minY = std::numeric_limits<float>::max();
// 	float maxY = std::numeric_limits<float>::lowest();
// 	float minZ = std::numeric_limits<float>::max();
// 	float maxZ = std::numeric_limits<float>::lowest();
// 	for (const auto& v : corners)
// 	{
// 		const auto trf = lightView * v;
// 		minX = std::min(minX, trf.x);
// 		maxX = std::max(maxX, trf.x);
// 		minY = std::min(minY, trf.y);
// 		maxY = std::max(maxY, trf.y);
// 		minZ = std::min(minZ, trf.z);
// 		maxZ = std::max(maxZ, trf.z);
// 	}
//
//
// 	// Tune this parameter according to the scene
// 	constexpr float zMult = 0.1f;
// 	if (minZ < 0)
// 	{
// 		minZ *= zMult;
// 	}
// 	else
// 	{
// 		minZ /= zMult;
// 	}
// 	if (maxZ < 0)
// 	{
// 		maxZ /= zMult;
// 	}
// 	else
// 	{
// 		maxZ *= zMult;
// 	}
//
// 	const glm::mat4 lightProjection = glm::ortho(minX, maxX, minY, maxY, minZ, maxZ);
// 	return lightProjection * lightView;
// }

glm::mat4 computeLightSpaceMatrix(float nearPlane, float farPlane)
{
	const float aspectRatio =
		static_cast<float>(retina_width) / static_cast<float>(retina_height);

	const auto projection = glm::perspective(
		glm::radians(myCamera.fov), aspectRatio, nearPlane, farPlane);

	const auto corners = getFrustumCornersWorldSpace(
		projection * myCamera.getViewMatrix());

	glm::vec3 center(0.0f);
	for (const auto& corner : corners)
		center += glm::vec3(corner);
	center /= static_cast<float>(corners.size());

	float radius = 0.0f;
	for (const auto& corner : corners)
		radius = std::max(radius, glm::length(glm::vec3(corner) - center));

	radius = std::ceil(radius * 16.0f) / 16.0f;

	const glm::vec3 direction =
		glm::normalize(glm::mat3(lightRotation) * lightDir);
	const glm::mat4 lightView =
		glm::lookAt(center + direction * (radius * 2.0f), center,
					glm::vec3(0.0f, 1.0f, 0.0f));

	float minZ = std::numeric_limits<float>::max();
	float maxZ = std::numeric_limits<float>::lowest();
	for (const auto& corner : corners)
	{
		const float z = (lightView * corner).z;
		minZ = std::min(minZ, z);
		maxZ = std::max(maxZ, z);
	}

	constexpr float depthPadding = 50.0f;
	const float extent = radius + 10.0f;

	const glm::mat4 lightProjection = glm::ortho(
		-extent, extent, -extent, extent,
		minZ - depthPadding, maxZ + depthPadding);

	return lightProjection * lightView;
}
std::vector<glm::mat4> getLightSpaceMatrices()
{
	std::vector<glm::mat4> ret;
	for (size_t i = 0; i < shadowCascadeLevels.size() + 1; ++i)
	{
		if (i == 0)
		{
			ret.push_back(computeLightSpaceMatrix(myCamera.nearPlane, shadowCascadeLevels[i]));
		}
		else if (i < shadowCascadeLevels.size())
		{
			ret.push_back(computeLightSpaceMatrix(shadowCascadeLevels[i - 1], shadowCascadeLevels[i]));
		}
		else
		{
			ret.push_back(computeLightSpaceMatrix(shadowCascadeLevels[i - 1], myCamera.farPlane));
		}
	}
	return ret;
}



void drawObjects(gps::Shader shader, bool depthPass) {
		
	shader.useShaderProgram();
	
	model = glm::rotate(glm::mat4(1.0f), glm::radians(angleY), glm::vec3(0.0f, 1.0f, 0.0f));
	glUniformMatrix4fv(glGetUniformLocation(shader.shaderProgram, "model"), 1, GL_FALSE, glm::value_ptr(model));

	// do not send the normal matrix if we are rendering in the depth map
	if (!depthPass) {
		normalMatrix = glm::mat3(glm::inverseTranspose(view * model));
		glUniformMatrix3fv(normalMatrixLoc, 1, GL_FALSE, glm::value_ptr(normalMatrix));
	}

	nanosuit.Draw(shader);
	// oras.Draw(shader);

	model = glm::translate(glm::mat4(1.0f), glm::vec3(0.0f, -1.0f, 0.0f));
	model = glm::scale(model, glm::vec3(0.5f));
	glUniformMatrix4fv(glGetUniformLocation(shader.shaderProgram, "model"), 1, GL_FALSE, glm::value_ptr(model));

	// do not send the normal matrix if we are rendering in the depth map
	if (!depthPass) {
		normalMatrix = glm::mat3(glm::inverseTranspose(view * model));
		glUniformMatrix3fv(normalMatrixLoc, 1, GL_FALSE, glm::value_ptr(normalMatrix));
	}

	ground.Draw(shader);
	// teren.Draw(shader);

}

void renderScene() {

	lightRotation = glm::rotate(glm::mat4(1.0f), glm::radians(lightAngle), glm::vec3(0.0f, 1.0f, 0.0f));

	// depth maps creation pass
	depthMapShader.useShaderProgram();
	glUniformMatrix4fv(glGetUniformLocation(depthMapShader.shaderProgram, "lightSpaceTrMatrix"), 1, GL_FALSE, glm::value_ptr(computeLightSpaceTrMatrix()));
	glViewport(0,0,SHADOW_RESOLUTION,SHADOW_RESOLUTION);
	glBindFramebuffer(GL_FRAMEBUFFER, shadowMapFBO);
	glClear(GL_DEPTH_BUFFER_BIT);
	drawObjects(depthMapShader, true);
	glBindFramebuffer(GL_FRAMEBUFFER, 0);

	// render depth map on screen - toggled with the M key
	if (showDepthMap) {
		glViewport(0, 0, retina_width, retina_height);

		glClear(GL_COLOR_BUFFER_BIT);

		screenQuadShader.useShaderProgram();

		//bind the depth map
		glActiveTexture(GL_TEXTURE0);
		glBindTexture(GL_TEXTURE_2D, depthMapTexture);
		glUniform1i(glGetUniformLocation(screenQuadShader.shaderProgram, "depthMap"), 0);

		glDisable(GL_DEPTH_TEST);
		screenQuad.Draw(screenQuadShader);
		glEnable(GL_DEPTH_TEST);
	}
	else {

		if (wireframeMode)
			glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);
		else
			glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);

		// final scene rendering pass (with shadows)
		glViewport(0, 0, retina_width, retina_height);

		glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

		myCustomShader.useShaderProgram();

		view = myCamera.getViewMatrix();
		glUniformMatrix4fv(viewLoc, 1, GL_FALSE, glm::value_ptr(view));
		glUniform3fv(lightDirLoc, 1, glm::value_ptr(glm::inverseTranspose(glm::mat3(view * lightRotation)) * lightDir));

		//bind the shadow map
		glActiveTexture(GL_TEXTURE3);
		glBindTexture(GL_TEXTURE_2D, depthMapTexture);
		glUniform1i(glGetUniformLocation(myCustomShader.shaderProgram, "shadowMap"), 3);

		glUniformMatrix4fv(glGetUniformLocation(myCustomShader.shaderProgram, "lightSpaceTrMatrix"),
			1,
			GL_FALSE,
			glm::value_ptr(computeLightSpaceTrMatrix()));

		drawObjects(myCustomShader, false);

		//draw a white cube around the light

		lightShader.useShaderProgram();

		glUniformMatrix4fv(glGetUniformLocation(lightShader.shaderProgram, "view"), 1, GL_FALSE, glm::value_ptr(view));

		model = lightRotation;
		model = glm::translate(model, 1.0f * lightDir);
		model = glm::scale(model, glm::vec3(0.05f, 0.05f, 0.05f));
		glUniformMatrix4fv(glGetUniformLocation(lightShader.shaderProgram, "model"), 1, GL_FALSE, glm::value_ptr(model));

		lightCube.Draw(lightShader);
	}


}

void renderSceneCascade() {

	lightRotation = glm::rotate(glm::mat4(1.0f), glm::radians(lightAngle), glm::vec3(0.0f, 1.0f, 0.0f));

	const auto lightMatrices = getLightSpaceMatrices();
	glBindBuffer(GL_UNIFORM_BUFFER, lightSpaceMatricesUBO);
	for ( std::size_t i = 0; i < lightMatrices.size(); i++) {
		glBufferSubData(GL_UNIFORM_BUFFER, i * sizeof(glm::mat4),sizeof(glm::mat4),glm::value_ptr(lightMatrices[i]));

	}
	glBindBuffer(GL_UNIFORM_BUFFER, 0);

	glViewport(0,0,SHADOW_RESOLUTION,SHADOW_RESOLUTION);
	glBindFramebuffer(GL_FRAMEBUFFER, shadowMapCascadeFBO);
	glClear(GL_DEPTH_BUFFER_BIT);

	depthMapShaderCascade.useShaderProgram();
	drawObjects(depthMapShaderCascade, true);
	glBindFramebuffer(GL_FRAMEBUFFER, 0);
	if (wireframeMode)
		glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);
	else
		glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);

	// final scene rendering pass (with shadows)
	glViewport(0, 0, retina_width, retina_height);

	glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

	myCustomShader.useShaderProgram();



	view = myCamera.getViewMatrix();
	glUniformMatrix4fv(viewLoc, 1, GL_FALSE, glm::value_ptr(view));
	glUniform3fv(lightDirLoc, 1, glm::value_ptr(glm::inverseTranspose(glm::mat3(view * lightRotation)) * lightDir));

	//bind the shadow map
	glActiveTexture(GL_TEXTURE3);
	glBindTexture(GL_TEXTURE_2D_ARRAY, depthMapTextureCascade);
	glUniform1i(glGetUniformLocation(myCustomShader.shaderProgram, "shadowMap"),3);

	GLint cascadeDistanceLoc = glGetUniformLocation(myCustomShader.shaderProgram, "cascadePlaneDistances");
	glUniform1fv(cascadeDistanceLoc, shadowCascadeLevels.size(), shadowCascadeLevels.data());
	glUniform1i(glGetUniformLocation(myCustomShader.shaderProgram, "showCascadeColors"), isCascadeView);



	drawObjects(myCustomShader, false);

	//draw a white cube around the light

	lightShader.useShaderProgram();

	glUniformMatrix4fv(glGetUniformLocation(lightShader.shaderProgram, "view"), 1, GL_FALSE, glm::value_ptr(view));

	model = lightRotation;
	model = glm::translate(model, 1.0f * lightDir);
	model = glm::scale(model, glm::vec3(0.05f, 0.05f, 0.05f));
	glUniformMatrix4fv(glGetUniformLocation(lightShader.shaderProgram, "model"), 1, GL_FALSE, glm::value_ptr(model));

	lightCube.Draw(lightShader);

	// render depth map on screen - toggled with the M key
	// if (showDepthMap) {
	// 	glViewport(0, 0, retina_width, retina_height);
	//
	// 	glClear(GL_COLOR_BUFFER_BIT);
	//
	// 	screenQuadShader.useShaderProgram();
	//
	// 	//bind the depth map
	// 	glActiveTexture(GL_TEXTURE0);
	// 	glBindTexture(GL_TEXTURE_2D, depthMapShaderCascade);
	// 	glUniform1i(glGetUniformLocation(screenQuadShader.shaderProgram, "depthMap"), 0);
	//
	// 	glDisable(GL_DEPTH_TEST);
	// 	screenQuad.Draw(screenQuadShader);
	// 	glEnable(GL_DEPTH_TEST);
	// }
	// else {

		// if (wireframeMode)
		// 	glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);
		// else
		// 	glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
		//
		// // final scene rendering pass (with shadows)
		// glViewport(0, 0, retina_width, retina_height);
		//
		// glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
		//
		// myCustomShader.useShaderProgram();
		//
		// view = myCamera.getViewMatrix();
		// glUniformMatrix4fv(viewLoc, 1, GL_FALSE, glm::value_ptr(view));
		// glUniform3fv(lightDirLoc, 1, glm::value_ptr(glm::inverseTranspose(glm::mat3(view * lightRotation)) * lightDir));
		//
		// //bind the shadow map
		// glActiveTexture(GL_TEXTURE3);
		// glBindTexture(GL_TEXTURE_2D, depthMapTexture);
		// glUniform1i(glGetUniformLocation(myCustomShader.shaderProgram, "shadowMap"), 3);
		//
		// glUniformMatrix4fv(glGetUniformLocation(myCustomShader.shaderProgram, "lightSpaceTrMatrix"),
		// 	1,
		// 	GL_FALSE,
		// 	glm::value_ptr(computeLightSpaceTrMatrix()));
		//
		// drawObjects(myCustomShader, false);
		//
		// //draw a white cube around the light
		//
		// lightShader.useShaderProgram();
		//
		// glUniformMatrix4fv(glGetUniformLocation(lightShader.shaderProgram, "view"), 1, GL_FALSE, glm::value_ptr(view));
		//
		// model = lightRotation;
		// model = glm::translate(model, 1.0f * lightDir);
		// model = glm::scale(model, glm::vec3(0.05f, 0.05f, 0.05f));
		// glUniformMatrix4fv(glGetUniformLocation(lightShader.shaderProgram, "model"), 1, GL_FALSE, glm::value_ptr(model));
		//
		// lightCube.Draw(lightShader);


}
void cleanup() {
	glDeleteTextures(1,& depthMapTexture);
	glBindFramebuffer(GL_FRAMEBUFFER, 0);
	glDeleteFramebuffers(1, &shadowMapFBO);
	glfwDestroyWindow(glWindow);
	//close GL context and any other GLFW resources
	glfwTerminate();
}

int main(int argc, const char * argv[]) {

	if (!initOpenGLWindow()) {
		glfwTerminate();
		return 1;
	}



	initOpenGLState();
	initObjects();
	initShaders();
	initUniforms();
	initCascadeFBO();
	// initFBO();

	glCheckError();

	while (!glfwWindowShouldClose(glWindow)) {
		float currentFrame = glfwGetTime();
		deltaTime = currentFrame - lastFrame;
		lastFrame = currentFrame;

		processMovement();
		// renderScene();
		renderSceneCascade();

		glfwPollEvents();
		glfwSwapBuffers(glWindow);
	}

	cleanup();

	return 0;
}
