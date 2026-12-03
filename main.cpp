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

#include <cmath>
#include <cstddef>
#include <iostream>
#include <random>
#include <stdexcept>
#include <vector>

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
float camera_speed = 1.8f;
float fov = 45.0f;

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

gps::Shader myCustomShader;
gps::Shader lightShader;
gps::Shader screenQuadShader;
gps::Shader depthMapShader;
gps::Shader grassShader;

struct GrassVertex {
	glm::vec3 position;
	glm::vec2 texCoords;
};

struct GrassInstance {
	glm::vec4 positionAndSeed;
	glm::vec2 rotationAndScale;
};

GLuint grassVAO = 0;
GLuint grassVertexBuffer = 0;
GLuint grassInstanceBuffer = 0;
GLuint grassTexture = 0;
GLsizei grassInstanceCount = 0;

// SHADOWS:
GLuint shadowMapFBO;
GLuint depthMapTexture;
const unsigned int SHADOW_WIDTH = 2048;
const unsigned int SHADOW_HEIGHT = 2048;
bool showDepthMap;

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

	projection = glm::perspective(glm::radians(fov), (float)retina_width / (float)retina_height, 0.1f, 1000.0f);

	myCustomShader.useShaderProgram();
	glUniformMatrix4fv(glGetUniformLocation(myCustomShader.shaderProgram, "projection"),1, GL_FALSE, glm::value_ptr(projection));

	lightShader.useShaderProgram();
	glUniformMatrix4fv(glGetUniformLocation(lightShader.shaderProgram, "projection"), 1, GL_FALSE, glm::value_ptr(projection));

}

void windowResizeCallback(GLFWwindow* window, int width, int height) {
	fprintf(stdout, "window resized to width: %d , and height: %d\n", width, height);
	//TODO
}

void keyboardCallback(GLFWwindow* window, int key, int scancode, int action, int mode) {
	if (key == GLFW_KEY_ESCAPE && action == GLFW_PRESS)
		glfwSetWindowShouldClose(window, GL_TRUE);

	if (key == GLFW_KEY_M && action == GLFW_PRESS)
		showDepthMap = !showDepthMap;

	if (key == GLFW_KEY_I && action == GLFW_PRESS)
		wireframeMode = !wireframeMode;
	if (key == GLFW_KEY_LEFT_SHIFT) {
		if (action == GLFW_PRESS)
			camera_speed = 3.6f;
		else
			camera_speed = 1.8f;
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
	fov -= (float)yoffset;
	if (fov < 1.0f)
		fov = 1.0f;
	if (fov > 90.0f)
		fov = 90.0f;

	projection= glm::perspective(glm::radians(fov), (float)retina_width / (float)retina_height, 0.1f, 1000.0f);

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
		myCamera.move(gps::MOVE_FORWARD, camera_speed);
	}

	if (pressedKeys[GLFW_KEY_S]) {
		myCamera.move(gps::MOVE_BACKWARD, camera_speed);
	}

	if (pressedKeys[GLFW_KEY_A]) {
		myCamera.move(gps::MOVE_LEFT, camera_speed);
	}

	if (pressedKeys[GLFW_KEY_D]) {
		myCamera.move(gps::MOVE_RIGHT, camera_speed);
	}
	if (pressedKeys[GLFW_KEY_SPACE]) {
		myCamera.move(gps::MOVE_UP, camera_speed);
	}
	if (pressedKeys[GLFW_KEY_LEFT_CONTROL]) {
		myCamera.move(gps::MOVE_DOWN, camera_speed);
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

	glfwSetWindowSizeCallback(glWindow, windowResizeCallback);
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
	grassShader.loadShader(SHADERS_PATH "grass.vert", SHADERS_PATH "grass.frag");
}

glm::mat4 computeLightSpaceTrMatrix();

void initGrass() {
	constexpr float pi = 3.14159265359f;
	constexpr int tuftCount = 1000;
	constexpr float floorExtent = 8.2f;

	const GrassVertex cardVertices[] = {
		{{-0.5f, 0.0f, 0.0f}, {0.0f, 1.0f}},
		{{ 0.5f, 0.0f, 0.0f}, {1.0f, 1.0f}},
		{{ 0.5f, 1.0f, 0.0f}, {1.0f, 0.0f}},
		{{-0.5f, 0.0f, 0.0f}, {0.0f, 1.0f}},
		{{ 0.5f, 1.0f, 0.0f}, {1.0f, 0.0f}},
		{{-0.5f, 1.0f, 0.0f}, {0.0f, 0.0f}},

		{{-0.5f, 0.0f, pi / 3.0f}, {0.0f, 1.0f}},
		{{ 0.5f, 0.0f, pi / 3.0f}, {1.0f, 1.0f}},
		{{ 0.5f, 1.0f, pi / 3.0f}, {1.0f, 0.0f}},
		{{-0.5f, 0.0f, pi / 3.0f}, {0.0f, 1.0f}},
		{{ 0.5f, 1.0f, pi / 3.0f}, {1.0f, 0.0f}},
		{{-0.5f, 1.0f, pi / 3.0f}, {0.0f, 0.0f}},

		{{-0.5f, 0.0f, 2.0f * pi / 3.0f}, {0.0f, 1.0f}},
		{{ 0.5f, 0.0f, 2.0f * pi / 3.0f}, {1.0f, 1.0f}},
		{{ 0.5f, 1.0f, 2.0f * pi / 3.0f}, {1.0f, 0.0f}},
		{{-0.5f, 0.0f, 2.0f * pi / 3.0f}, {0.0f, 1.0f}},
		{{ 0.5f, 1.0f, 2.0f * pi / 3.0f}, {1.0f, 0.0f}},
		{{-0.5f, 1.0f, 2.0f * pi / 3.0f}, {0.0f, 0.0f}}
	};

	int imageWidth = 0;
	int imageHeight = 0;
	int channels = 0;
	unsigned char* image = stbi_load(
		OBJECTS_PATH "grass/grass_clump.png",
		&imageWidth, &imageHeight, &channels, 4);
	if (!image) {
		throw std::runtime_error("Could not load grass texture: " OBJECTS_PATH "grass/grass_clump.png");
	}

	glGenTextures(1, &grassTexture);
	glBindTexture(GL_TEXTURE_2D, grassTexture);
	glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, imageWidth, imageHeight, 0,
		GL_RGBA, GL_UNSIGNED_BYTE, image);
	glGenerateMipmap(GL_TEXTURE_2D);
	stbi_image_free(image);

	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
	glBindTexture(GL_TEXTURE_2D, 0);

	std::mt19937 random(23);
	std::uniform_real_distribution<float> position(-floorExtent, floorExtent);
	std::uniform_real_distribution<float> unit(0.0f, 1.0f);
	std::uniform_real_distribution<float> angle(0.0f, 2.0f * pi);
	std::uniform_real_distribution<float> scale(0.75f, 1.25f);

	std::vector<GrassInstance> instances;
	instances.reserve(tuftCount);
	for (int i = 0; i < tuftCount; ++i) {
		instances.push_back({
			glm::vec4(position(random), 0.03f, position(random), unit(random)),
			glm::vec2(angle(random), scale(random))
		});
	}
	grassInstanceCount = static_cast<GLsizei>(instances.size());

	glGenVertexArrays(1, &grassVAO);
	glBindVertexArray(grassVAO);

	glGenBuffers(1, &grassVertexBuffer);
	glBindBuffer(GL_ARRAY_BUFFER, grassVertexBuffer);
	glBufferData(GL_ARRAY_BUFFER, sizeof(cardVertices), cardVertices, GL_STATIC_DRAW);
	glEnableVertexAttribArray(0);
	glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(GrassVertex),
		reinterpret_cast<void*>(offsetof(GrassVertex, position)));
	glEnableVertexAttribArray(1);
	glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, sizeof(GrassVertex),
		reinterpret_cast<void*>(offsetof(GrassVertex, texCoords)));

	glGenBuffers(1, &grassInstanceBuffer);
	glBindBuffer(GL_ARRAY_BUFFER, grassInstanceBuffer);
	glBufferData(GL_ARRAY_BUFFER, instances.size() * sizeof(GrassInstance),
		instances.data(), GL_STATIC_DRAW);
	glEnableVertexAttribArray(2);
	glVertexAttribPointer(2, 4, GL_FLOAT, GL_FALSE, sizeof(GrassInstance),
		reinterpret_cast<void*>(offsetof(GrassInstance, positionAndSeed)));
	glVertexAttribDivisor(2, 1);
	glEnableVertexAttribArray(3);
	glVertexAttribPointer(3, 2, GL_FLOAT, GL_FALSE, sizeof(GrassInstance),
		reinterpret_cast<void*>(offsetof(GrassInstance, rotationAndScale)));
	glVertexAttribDivisor(3, 1);

	glBindVertexArray(0);
}

void drawGrass(bool shadowPass) {
	grassShader.useShaderProgram();

	const glm::mat4 groundModel =
		glm::scale(glm::translate(glm::mat4(1.0f), glm::vec3(0.0f, -1.0f, 0.0f)),
			glm::vec3(0.5f));
	const glm::mat4 grassView = shadowPass ? glm::mat4(1.0f) : view;
	const glm::mat4 grassProjection = shadowPass ? computeLightSpaceTrMatrix() : projection;

	glUniformMatrix4fv(glGetUniformLocation(grassShader.shaderProgram, "model"),
		1, GL_FALSE, glm::value_ptr(groundModel));
	glUniformMatrix4fv(glGetUniformLocation(grassShader.shaderProgram, "view"),
		1, GL_FALSE, glm::value_ptr(grassView));
	glUniformMatrix4fv(glGetUniformLocation(grassShader.shaderProgram, "projection"),
		1, GL_FALSE, glm::value_ptr(grassProjection));
	glUniform1f(glGetUniformLocation(grassShader.shaderProgram, "time"),
		static_cast<float>(glfwGetTime()));
	glUniform1f(glGetUniformLocation(grassShader.shaderProgram, "bladeWidth"), 3.0f);
	glUniform1f(glGetUniformLocation(grassShader.shaderProgram, "bladeHeight"), 0.6f);
	glUniform3f(glGetUniformLocation(grassShader.shaderProgram, "windDirection"),
		1.0f, 0.0f, 0.35f);
	glUniform3f(glGetUniformLocation(grassShader.shaderProgram, "lightDir"),
		0.5f, 1.0f, 0.3f);

	glActiveTexture(GL_TEXTURE0);
	glBindTexture(GL_TEXTURE_2D, grassTexture);
	glUniform1i(glGetUniformLocation(grassShader.shaderProgram, "grassTexture"), 0);

	glDisable(GL_CULL_FACE);
	glBindVertexArray(grassVAO);
	glDrawArraysInstanced(GL_TRIANGLES, 0, 18, grassInstanceCount);
	glBindVertexArray(0);
	glEnable(GL_CULL_FACE);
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
	
	projection = glm::perspective(glm::radians(fov), (float)retina_width / (float)retina_height, 0.1f, 1000.0f);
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
	//TODO - Create the FBO, the depth texture and attach the depth texture to the FBO
	glGenFramebuffers(1, &shadowMapFBO);

	glGenTextures(1, &depthMapTexture);
	glBindTexture(GL_TEXTURE_2D, depthMapTexture);
	glTexImage2D(GL_TEXTURE_2D, 0, GL_DEPTH_COMPONENT, SHADOW_WIDTH, SHADOW_HEIGHT, 0,GL_DEPTH_COMPONENT, GL_FLOAT, NULL);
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

glm::mat4 computeLightSpaceTrMatrix() {
	//TODO - Return the light-space transformation matrix
	glm::vec3 lightPostion = lightRotation * glm::vec4(lightDir,1.0f);
	auto lightView = glm::lookAt(lightPostion, glm::vec3(0.0f),glm::vec3(0.0f, 1.0f, 0.0f));
	const GLfloat near_plane = 0.1f, far_plane = 6.0f;

	auto lightProj = glm::ortho(-1.0f, 1.0f, -1.0f, 1.0f, near_plane, far_plane);
	return lightProj * lightView;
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

	model = glm::translate(glm::mat4(1.0f), glm::vec3(0.0f, -1.0f, 0.0f));
	model = glm::scale(model, glm::vec3(0.5f));
	glUniformMatrix4fv(glGetUniformLocation(shader.shaderProgram, "model"), 1, GL_FALSE, glm::value_ptr(model));

	// do not send the normal matrix if we are rendering in the depth map
	if (!depthPass) {
		normalMatrix = glm::mat3(glm::inverseTranspose(view * model));
		glUniformMatrix3fv(normalMatrixLoc, 1, GL_FALSE, glm::value_ptr(normalMatrix));
	}

	ground.Draw(shader);	
}

void renderScene() {

	lightRotation = glm::rotate(glm::mat4(1.0f), glm::radians(lightAngle), glm::vec3(0.0f, 1.0f, 0.0f));

	// depth maps creation pass
	depthMapShader.useShaderProgram();
	glUniformMatrix4fv(glGetUniformLocation(depthMapShader.shaderProgram, "lightSpaceTrMatrix"), 1, GL_FALSE, glm::value_ptr(computeLightSpaceTrMatrix()));
	glViewport(0,0,SHADOW_WIDTH,SHADOW_HEIGHT);
	glBindFramebuffer(GL_FRAMEBUFFER, shadowMapFBO);
	glClear(GL_DEPTH_BUFFER_BIT);
	drawObjects(depthMapShader, true);
	drawGrass(true);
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
		drawGrass(false);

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

void cleanup() {
	glDeleteTextures(1, &grassTexture);
	glDeleteBuffers(1, &grassVertexBuffer);
	glDeleteBuffers(1, &grassInstanceBuffer);
	glDeleteVertexArrays(1, &grassVAO);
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
	initGrass();
	initUniforms();
	initFBO();

	glCheckError();

	while (!glfwWindowShouldClose(glWindow)) {
		float currentFrame = glfwGetTime();
		deltaTime = currentFrame - lastFrame;
		lastFrame = currentFrame;

		processMovement();
		renderScene();		

		glfwPollEvents();
		glfwSwapBuffers(glWindow);
	}

	cleanup();

	return 0;
}
