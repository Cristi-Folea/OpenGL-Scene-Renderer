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
#include <cmath>
#include <cstdint>
#include <string>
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

struct DirectionalLight {
	glm::vec3 direction;
	glm::vec3 color;
};

struct ModelBounds {
	glm::vec3 minimum;
	glm::vec3 maximum;
	bool valid;
};

struct GrassInstance {
	glm::vec4 positionYaw;
	glm::vec2 heightPhase;
};

struct GrassTriangle {
	glm::vec3 first;
	glm::vec3 second;
	glm::vec3 third;
	float minimumX;
	float maximumX;
	float minimumZ;
	float maximumZ;
};

std::vector<DirectionalLight> directionalLights;
std::vector<GrassTriangle> grassTerrainTriangles;
std::vector<std::vector<size_t>> grassTriangleBins;
std::vector<GrassInstance> grassInstances;
std::vector<GrassInstance> visibleGrassInstances;
float grassTerrainMinimumX;
float grassTerrainMinimumZ;
int grassTerrainBinColumns;
int grassTerrainBinRows;
ModelBounds nanosuitBounds;
ModelBounds groundBounds;
ModelBounds terrainBounds;
ModelBounds cityBounds;

float angleY = 1.5f;

// RENDERER:
bool wireframeMode = false;

// CAMERA:
gps::Camera myCamera(
				glm::vec3(0.0f, 2.0f, 5.5f),
				glm::vec3(0.0f, 0.0f, 0.0f),
				glm::vec3(0.0f, 1.0f, 0.0f));
#define INITIAL_CAMERA_SPEED 100.0f
float camera_speed = INITIAL_CAMERA_SPEED;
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
//gps::Model3D sphere;
gps::Model3D teren;
gps::Model3D oras;

gps::Shader myCustomShader;
gps::Shader lightShader;
gps::Shader screenQuadShader;
gps::Shader depthMapShader;

// SHADOWS:
GLuint shadowMapFBO;
GLuint depthMapTexture;
const unsigned int SHADOW_WIDTH = 1024;
const unsigned int SHADOW_HEIGHT = 1024;
const int CASCADE_COUNT = 4;
const int MAX_DIRECTIONAL_LIGHTS = 4;
const float SHADOW_FAR_PLANE = 1000.0f;
const float CASCADE_BLEND_FRACTION = 0.1f;
bool showDepthMap;
bool showCascadeColors = false;
bool grassEnabled = true;
GLuint grassVertexArray;
GLuint visibleGrassVertexArray;
GLuint grassVertexBuffer;
GLuint grassInstanceBuffer;
GLuint visibleGrassInstanceBuffer;
GLuint grassTexture;
GLsizei grassInstanceCount;
const float GRASS_PATCH_RADIUS = 100.0f;
const float GRASS_PATCH_UPDATE_DISTANCE = 1.0f;
const float GRASS_TRIANGLE_BIN_SIZE = 32.0f;
const float GRASS_CULLING_RADIUS = 1.5f;
const int GRASS_INSTANCE_TARGET = 90000;
const float GRASS_TIME_SCALE = 1.4f;
const float GRASS_WIND_STRENGTH = 0.3f;
glm::vec2 lastGrassPatchCenter(0.0f);
bool grassPatchInitialized = false;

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

	if (key == GLFW_KEY_N && action == GLFW_PRESS)
		showCascadeColors = !showCascadeColors;

	if (key == GLFW_KEY_G && action == GLFW_PRESS) {
		grassEnabled = !grassEnabled;
		grassPatchInitialized = false;
	}

	if (key == GLFW_KEY_I && action == GLFW_PRESS)
		wireframeMode = !wireframeMode;
	if (key == GLFW_KEY_LEFT_SHIFT) {
		if (action == GLFW_PRESS)
			camera_speed = 2 * INITIAL_CAMERA_SPEED;
		else
			camera_speed = INITIAL_CAMERA_SPEED;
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
	//sphere.LoadModel(OBJECTS_PATH "sphere/sphere.obj");
	teren.LoadModel(OBJECTS_PATH "teren/teren.obj");
	oras.LoadModel(OBJECTS_PATH "oras/oras.obj");

	nanosuitBounds.valid = nanosuit.getBoundingBox(nanosuitBounds.minimum, nanosuitBounds.maximum);
	groundBounds.valid = ground.getBoundingBox(groundBounds.minimum, groundBounds.maximum);
	terrainBounds.valid = teren.getBoundingBox(terrainBounds.minimum, terrainBounds.maximum);
	cityBounds.valid = oras.getBoundingBox(cityBounds.minimum, cityBounds.maximum);
}

void addGrassVertex(
	std::vector<gps::Vertex>& vertices,
	const glm::vec3& position,
	const glm::vec3& normal,
	const glm::vec2& texCoords) {
	gps::Vertex vertex;
	vertex.Position = position;
	vertex.Normal = normal;
	vertex.TexCoords = texCoords;
	vertices.push_back(vertex);
}

void addGrassBladePlane(
	std::vector<gps::Vertex>& vertices,
	const glm::vec3& side,
	const glm::vec3& normal) {
	glm::vec3 baseLeft = -side * 0.045f;
	glm::vec3 baseRight = side * 0.045f;
	glm::vec3 tipLeft = -side * 0.006f + glm::vec3(0.0f, 1.0f, 0.0f);
	glm::vec3 tipRight = side * 0.006f + glm::vec3(0.0f, 1.0f, 0.0f);

	addGrassVertex(vertices, baseLeft, normal, glm::vec2(0.0f, 0.0f));
	addGrassVertex(vertices, baseRight, normal, glm::vec2(1.0f, 0.0f));
	addGrassVertex(vertices, tipRight, normal, glm::vec2(1.0f, 1.0f));
	addGrassVertex(vertices, baseLeft, normal, glm::vec2(0.0f, 0.0f));
	addGrassVertex(vertices, tipRight, normal, glm::vec2(1.0f, 1.0f));
	addGrassVertex(vertices, tipLeft, normal, glm::vec2(0.0f, 1.0f));
}

int getGrassBinCoordinate(float position, float minimum, int binCount) {
	int coordinate = (int)std::floor((position - minimum) / GRASS_TRIANGLE_BIN_SIZE);
	return glm::clamp(coordinate, 0, binCount - 1);
}

void buildGrassTriangleBins() {
	grassTerrainMinimumX = grassTerrainTriangles[0].minimumX;
	grassTerrainMinimumZ = grassTerrainTriangles[0].minimumZ;
	float grassTerrainMaximumX = grassTerrainTriangles[0].maximumX;
	float grassTerrainMaximumZ = grassTerrainTriangles[0].maximumZ;

	for (size_t triangleIndex = 1; triangleIndex < grassTerrainTriangles.size(); triangleIndex++) {
		const GrassTriangle& triangle = grassTerrainTriangles[triangleIndex];
		grassTerrainMinimumX = glm::min(grassTerrainMinimumX, triangle.minimumX);
		grassTerrainMinimumZ = glm::min(grassTerrainMinimumZ, triangle.minimumZ);
		grassTerrainMaximumX = glm::max(grassTerrainMaximumX, triangle.maximumX);
		grassTerrainMaximumZ = glm::max(grassTerrainMaximumZ, triangle.maximumZ);
	}

	grassTerrainBinColumns = (int)std::ceil(
		(grassTerrainMaximumX - grassTerrainMinimumX) / GRASS_TRIANGLE_BIN_SIZE) + 1;
	grassTerrainBinRows = (int)std::ceil(
		(grassTerrainMaximumZ - grassTerrainMinimumZ) / GRASS_TRIANGLE_BIN_SIZE) + 1;
	grassTriangleBins.resize(grassTerrainBinColumns * grassTerrainBinRows);

	for (size_t triangleIndex = 0; triangleIndex < grassTerrainTriangles.size(); triangleIndex++) {
		const GrassTriangle& triangle = grassTerrainTriangles[triangleIndex];
		int firstColumn = getGrassBinCoordinate(
			triangle.minimumX, grassTerrainMinimumX, grassTerrainBinColumns);
		int lastColumn = getGrassBinCoordinate(
			triangle.maximumX, grassTerrainMinimumX, grassTerrainBinColumns);
		int firstRow = getGrassBinCoordinate(
			triangle.minimumZ, grassTerrainMinimumZ, grassTerrainBinRows);
		int lastRow = getGrassBinCoordinate(
			triangle.maximumZ, grassTerrainMinimumZ, grassTerrainBinRows);

		for (int row = firstRow; row <= lastRow; row++) {
			for (int column = firstColumn; column <= lastColumn; column++) {
				grassTriangleBins[row * grassTerrainBinColumns + column].push_back(triangleIndex);
			}
		}
	}
}

unsigned int getGrassCellSeed(int cellX, int cellZ) {
	unsigned int seed = (unsigned int)cellX * 0x8da6b343u ^
		(unsigned int)cellZ * 0xd8163841u;
	seed ^= seed >> 16;
	seed *= 0x7feb352du;
	seed ^= seed >> 15;
	seed *= 0x846ca68bu;
	seed ^= seed >> 16;
	return seed == 0 ? 1u : seed;
}

float getGrassRandom(unsigned int& seed) {
	seed ^= seed << 13;
	seed ^= seed >> 17;
	seed ^= seed << 5;
	return (seed & 0x00ffffffu) / 16777216.0f;
}

bool getTerrainHeight(float x, float z, float& height) {
	if (x < grassTerrainMinimumX || z < grassTerrainMinimumZ)
		return false;

	int column = (int)std::floor((x - grassTerrainMinimumX) / GRASS_TRIANGLE_BIN_SIZE);
	int row = (int)std::floor((z - grassTerrainMinimumZ) / GRASS_TRIANGLE_BIN_SIZE);
	if (column < 0 || column >= grassTerrainBinColumns ||
		row < 0 || row >= grassTerrainBinRows)
		return false;

	const std::vector<size_t>& triangleIndices =
		grassTriangleBins[row * grassTerrainBinColumns + column];
	for (size_t index = 0; index < triangleIndices.size(); index++) {
		const GrassTriangle& triangle = grassTerrainTriangles[triangleIndices[index]];
		float denominator =
			(triangle.second.z - triangle.third.z) * (triangle.first.x - triangle.third.x) +
			(triangle.third.x - triangle.second.x) * (triangle.first.z - triangle.third.z);
		if (std::abs(denominator) < 0.000001f)
			continue;

		float firstWeight =
			((triangle.second.z - triangle.third.z) * (x - triangle.third.x) +
				(triangle.third.x - triangle.second.x) * (z - triangle.third.z)) /
			denominator;
		float secondWeight =
			((triangle.third.z - triangle.first.z) * (x - triangle.third.x) +
				(triangle.first.x - triangle.third.x) * (z - triangle.third.z)) /
			denominator;
		float thirdWeight = 1.0f - firstWeight - secondWeight;
		if (firstWeight < -0.0001f || secondWeight < -0.0001f || thirdWeight < -0.0001f)
			continue;

		height = firstWeight * triangle.first.y +
			secondWeight * triangle.second.y +
			thirdWeight * triangle.third.y;
		return true;
	}

	return false;
}

bool initializeGrass() {
	std::vector<glm::vec3> terrainVertices;
	if (!teren.getSurfaceTriangles(terrainVertices)) {
		std::cerr << "Cannot generate grass: terrain has no triangle data." << std::endl;
		return false;
	}

	glm::mat4 terrainModel = glm::translate(glm::mat4(1.0f), glm::vec3(0.0f, -1.0f, 0.0f));
	terrainModel = glm::scale(terrainModel, glm::vec3(0.5f));

	for (size_t vertexIndex = 0; vertexIndex + 2 < terrainVertices.size(); vertexIndex += 3) {
		glm::vec3 first = glm::vec3(terrainModel * glm::vec4(terrainVertices[vertexIndex], 1.0f));
		glm::vec3 second = glm::vec3(terrainModel * glm::vec4(terrainVertices[vertexIndex + 1], 1.0f));
		glm::vec3 third = glm::vec3(terrainModel * glm::vec4(terrainVertices[vertexIndex + 2], 1.0f));
		glm::vec3 crossProduct = glm::cross(second - first, third - first);
		float doubledArea = glm::length(crossProduct);

		if (doubledArea <= 0.0001f || crossProduct.y / doubledArea < 0.8f)
			continue;

		GrassTriangle triangle;
		triangle.first = first;
		triangle.second = second;
		triangle.third = third;
		triangle.minimumX = glm::min(first.x, glm::min(second.x, third.x));
		triangle.maximumX = glm::max(first.x, glm::max(second.x, third.x));
		triangle.minimumZ = glm::min(first.z, glm::min(second.z, third.z));
		triangle.maximumZ = glm::max(first.z, glm::max(second.z, third.z));
		grassTerrainTriangles.push_back(triangle);
	}

	if (grassTerrainTriangles.empty()) {
		std::cerr << "Cannot generate grass: terrain has no upward-facing surfaces." << std::endl;
		return false;
	}
	buildGrassTriangleBins();

	std::vector<gps::Vertex> bladeVertices;
	addGrassBladePlane(bladeVertices, glm::vec3(1.0f, 0.0f, 0.0f), glm::vec3(0.0f, 0.0f, 1.0f));
	addGrassBladePlane(bladeVertices, glm::vec3(0.0f, 0.0f, 1.0f), glm::vec3(1.0f, 0.0f, 0.0f));

	glGenVertexArrays(1, &grassVertexArray);
	glGenBuffers(1, &grassVertexBuffer);
	glGenBuffers(1, &grassInstanceBuffer);

	glBindVertexArray(grassVertexArray);
	glBindBuffer(GL_ARRAY_BUFFER, grassVertexBuffer);
	glBufferData(
		GL_ARRAY_BUFFER,
		bladeVertices.size() * sizeof(gps::Vertex),
		bladeVertices.data(),
		GL_STATIC_DRAW);
	glEnableVertexAttribArray(0);
	glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(gps::Vertex), (void*)offsetof(gps::Vertex, Position));
	glEnableVertexAttribArray(1);
	glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(gps::Vertex), (void*)offsetof(gps::Vertex, Normal));
	glEnableVertexAttribArray(2);
	glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, sizeof(gps::Vertex), (void*)offsetof(gps::Vertex, TexCoords));

	glBindBuffer(GL_ARRAY_BUFFER, grassInstanceBuffer);
	glBufferData(
		GL_ARRAY_BUFFER,
		GRASS_INSTANCE_TARGET * sizeof(GrassInstance),
		NULL,
		GL_DYNAMIC_DRAW);
	glEnableVertexAttribArray(3);
	glVertexAttribPointer(3, 4, GL_FLOAT, GL_FALSE, sizeof(GrassInstance), (void*)offsetof(GrassInstance, positionYaw));
	glVertexAttribDivisor(3, 1);
	glEnableVertexAttribArray(4);
	glVertexAttribPointer(4, 2, GL_FLOAT, GL_FALSE, sizeof(GrassInstance), (void*)offsetof(GrassInstance, heightPhase));
	glVertexAttribDivisor(4, 1);
	glBindVertexArray(0);

	glGenVertexArrays(1, &visibleGrassVertexArray);
	glGenBuffers(1, &visibleGrassInstanceBuffer);
	glBindVertexArray(visibleGrassVertexArray);
	glBindBuffer(GL_ARRAY_BUFFER, grassVertexBuffer);
	glEnableVertexAttribArray(0);
	glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(gps::Vertex), (void*)offsetof(gps::Vertex, Position));
	glEnableVertexAttribArray(1);
	glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(gps::Vertex), (void*)offsetof(gps::Vertex, Normal));
	glEnableVertexAttribArray(2);
	glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, sizeof(gps::Vertex), (void*)offsetof(gps::Vertex, TexCoords));
	glBindBuffer(GL_ARRAY_BUFFER, visibleGrassInstanceBuffer);
	glBufferData(
		GL_ARRAY_BUFFER,
		GRASS_INSTANCE_TARGET * sizeof(GrassInstance),
		NULL,
		GL_STREAM_DRAW);
	glEnableVertexAttribArray(3);
	glVertexAttribPointer(3, 4, GL_FLOAT, GL_FALSE, sizeof(GrassInstance), (void*)offsetof(GrassInstance, positionYaw));
	glVertexAttribDivisor(3, 1);
	glEnableVertexAttribArray(4);
	glVertexAttribPointer(4, 2, GL_FLOAT, GL_FALSE, sizeof(GrassInstance), (void*)offsetof(GrassInstance, heightPhase));
	glVertexAttribDivisor(4, 1);
	glBindVertexArray(0);

	const unsigned char grassColor[] = {75, 135, 38, 255};
	glGenTextures(1, &grassTexture);
	glBindTexture(GL_TEXTURE_2D, grassTexture);
	glTexImage2D(GL_TEXTURE_2D, 0, GL_SRGB8_ALPHA8, 1, 1, 0, GL_RGBA, GL_UNSIGNED_BYTE, grassColor);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

	return true;
}

void updateGrassPatch(const glm::vec3& cameraPosition) {
	glm::vec2 cameraCenter(cameraPosition.x, cameraPosition.z);
	glm::vec2 movement = cameraCenter - lastGrassPatchCenter;
	float updateDistanceSquared = GRASS_PATCH_UPDATE_DISTANCE * GRASS_PATCH_UPDATE_DISTANCE;
	if (grassPatchInitialized && glm::dot(movement, movement) < updateDistanceSquared)
		return;

	float radiusSquared = GRASS_PATCH_RADIUS * GRASS_PATCH_RADIUS;
	grassInstances.clear();
	grassInstances.reserve(GRASS_INSTANCE_TARGET);
	int firstCellX = (int)std::floor(cameraCenter.x - GRASS_PATCH_RADIUS);
	int lastCellX = (int)std::ceil(cameraCenter.x + GRASS_PATCH_RADIUS);
	int firstCellZ = (int)std::floor(cameraCenter.y - GRASS_PATCH_RADIUS);
	int lastCellZ = (int)std::ceil(cameraCenter.y + GRASS_PATCH_RADIUS);

	for (int cellZ = firstCellZ;
		cellZ <= lastCellZ && grassInstances.size() < GRASS_INSTANCE_TARGET;
		cellZ++) {
		for (int cellX = firstCellX;
			cellX <= lastCellX && grassInstances.size() < GRASS_INSTANCE_TARGET;
			cellX++) {
			unsigned int seed = getGrassCellSeed(cellX, cellZ);
			for (int sample = 0; sample < 4 && grassInstances.size() < GRASS_INSTANCE_TARGET; sample++) {
				int subCellX = sample % 2;
				int subCellZ = sample / 2;
				float x = cellX + (subCellX + getGrassRandom(seed)) * 0.5f;
				float z = cellZ + (subCellZ + getGrassRandom(seed)) * 0.5f;
				glm::vec2 fromCenter(x - cameraCenter.x, z - cameraCenter.y);
				if (glm::dot(fromCenter, fromCenter) > radiusSquared)
					continue;

				float height;
				if (!getTerrainHeight(x, z, height))
					continue;

				GrassInstance instance;
				instance.positionYaw = glm::vec4(x, height + 0.015f, z, getGrassRandom(seed) * 6.2831853f);
				instance.heightPhase = glm::vec2(
					3.0f + getGrassRandom(seed) * 0.55f,
					getGrassRandom(seed) * 6.2831853f);
				grassInstances.push_back(instance);
			}
		}
	}

	grassInstanceCount = (GLsizei)grassInstances.size();
	if (!grassInstances.empty()) {
		glBindBuffer(GL_ARRAY_BUFFER, grassInstanceBuffer);
		glBufferSubData(
			GL_ARRAY_BUFFER,
			0,
			grassInstances.size() * sizeof(GrassInstance),
			grassInstances.data());
	}
	lastGrassPatchCenter = cameraCenter;
	grassPatchInitialized = true;
}

void drawGrass(
	gps::Shader shader,
	float time,
	const std::vector<glm::vec4>& frustumPlanes,
	bool cullToFrustum) {
	if (!grassEnabled || grassInstanceCount == 0)
		return;

	GLuint vertexArray = grassVertexArray;
	GLsizei instanceCount = grassInstanceCount;
	if (cullToFrustum) {
		visibleGrassInstances.clear();
		for (size_t instanceIndex = 0; instanceIndex < grassInstances.size(); instanceIndex++) {
			const GrassInstance& instance = grassInstances[instanceIndex];
			glm::vec3 position(instance.positionYaw);
			bool outsideFrustum = false;

			for (size_t planeIndex = 0; planeIndex < frustumPlanes.size(); planeIndex++) {
				const glm::vec4& plane = frustumPlanes[planeIndex];
				if (glm::dot(glm::vec3(plane), position) + plane.w < -GRASS_CULLING_RADIUS) {
					outsideFrustum = true;
					break;
				}
			}

			if (!outsideFrustum)
				visibleGrassInstances.push_back(instance);
		}

		if (visibleGrassInstances.empty())
			return;

		glBindBuffer(GL_ARRAY_BUFFER, visibleGrassInstanceBuffer);
		glBufferSubData(
			GL_ARRAY_BUFFER,
			0,
			visibleGrassInstances.size() * sizeof(GrassInstance),
			visibleGrassInstances.data());
		vertexArray = visibleGrassVertexArray;
		instanceCount = (GLsizei)visibleGrassInstances.size();
	}

	shader.useShaderProgram();
	glUniform1i(glGetUniformLocation(shader.shaderProgram, "isInstancedGrass"), 1);
	glUniform1f(glGetUniformLocation(shader.shaderProgram, "time"), time);
	glUniform1f(glGetUniformLocation(shader.shaderProgram, "timeScale"), GRASS_TIME_SCALE);
	glUniform1f(glGetUniformLocation(shader.shaderProgram, "windStrength"), GRASS_WIND_STRENGTH);

	if (shader.shaderProgram == myCustomShader.shaderProgram) {
		glActiveTexture(GL_TEXTURE0);
		glBindTexture(GL_TEXTURE_2D, grassTexture);
		glUniform1i(glGetUniformLocation(shader.shaderProgram, "diffuseTexture"), 0);
	}

	glBindVertexArray(vertexArray);
	glDrawArraysInstanced(GL_TRIANGLES, 0, 12, instanceCount);
	glBindVertexArray(0);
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
	lightRotation = glm::rotate(glm::mat4(1.0f), glm::radians(lightAngle), glm::vec3(0.0f, 1.0f, 0.0f));

	directionalLights.clear();
	DirectionalLight light;
	light.direction = glm::vec3(0.0f, 1.0f, 1.0f);
	light.color = glm::vec3(1.0f, 1.0f, 1.0f);
	directionalLights.push_back(light);

	lightShader.useShaderProgram();
	glUniformMatrix4fv(glGetUniformLocation(lightShader.shaderProgram, "projection"), 1, GL_FALSE, glm::value_ptr(projection));
}

void initFBO() {
	glGenFramebuffers(1, &shadowMapFBO);

	glGenTextures(1, &depthMapTexture);
	glBindTexture(GL_TEXTURE_2D_ARRAY, depthMapTexture);
	glTexImage3D(GL_TEXTURE_2D_ARRAY,
		0,
		GL_DEPTH_COMPONENT32F,
		SHADOW_WIDTH,
		SHADOW_HEIGHT,
		MAX_DIRECTIONAL_LIGHTS * CASCADE_COUNT,
		0,
		GL_DEPTH_COMPONENT,
		GL_FLOAT,
		NULL);
	glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
	glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_MAG_FILTER, GL_NEAREST);

	float borderColor[] = {1.0f, 1.0f, 1.0f, 1.0f};
	glTexParameterfv(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_BORDER_COLOR, borderColor);
	glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_BORDER);
	glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_BORDER);
	glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_WRAP_R, GL_CLAMP_TO_EDGE);

	// atach:
	glBindFramebuffer(GL_FRAMEBUFFER, shadowMapFBO);
	glDrawBuffer(GL_NONE);
	glReadBuffer(GL_NONE);

	glBindFramebuffer(GL_FRAMEBUFFER, 0);

}

std::vector<float> computeCascadeSplits() {
	const float cameraNearPlane = 0.1f;
	const float splitLambda = 0.65f;
	std::vector<float> splits(CASCADE_COUNT);

	for (int cascade = 0; cascade < CASCADE_COUNT; cascade++) {
		float fraction = (cascade + 1.0f) / CASCADE_COUNT;
		float logarithmicSplit = cameraNearPlane * std::pow(SHADOW_FAR_PLANE / cameraNearPlane, fraction);
		float uniformSplit = cameraNearPlane + (SHADOW_FAR_PLANE - cameraNearPlane) * fraction;
		splits[cascade] = splitLambda * logarithmicSplit + (1.0f - splitLambda) * uniformSplit;
	}

	splits[CASCADE_COUNT - 1] = SHADOW_FAR_PLANE;
	return splits;
}

void includeModelBounds(
	const ModelBounds& bounds,
	const glm::mat4& modelMatrix,
	glm::vec3& minimum,
	glm::vec3& maximum,
	bool& hasBounds) {
	if (!bounds.valid)
		return;

	for (int x = 0; x < 2; x++) {
		for (int y = 0; y < 2; y++) {
			for (int z = 0; z < 2; z++) {
				glm::vec3 corner(
					x == 0 ? bounds.minimum.x : bounds.maximum.x,
					y == 0 ? bounds.minimum.y : bounds.maximum.y,
					z == 0 ? bounds.minimum.z : bounds.maximum.z);
				glm::vec3 worldCorner = glm::vec3(modelMatrix * glm::vec4(corner, 1.0f));
				if (!hasBounds) {
					minimum = worldCorner;
					maximum = worldCorner;
					hasBounds = true;
				}
				else {
					minimum = glm::min(minimum, worldCorner);
					maximum = glm::max(maximum, worldCorner);
				}
			}
		}
	}
}

void computeSceneBounds(glm::vec3& minimum, glm::vec3& maximum) {
	bool hasBounds = false;

	glm::mat4 rotatingModel = glm::rotate(
		glm::mat4(1.0f),
		glm::radians(angleY),
		glm::vec3(0.0f, 1.0f, 0.0f));
	glm::mat4 groundModel = glm::translate(glm::mat4(1.0f), glm::vec3(0.0f, -1.0f, 0.0f));
	groundModel = glm::scale(groundModel, glm::vec3(0.5f));

	includeModelBounds(nanosuitBounds, rotatingModel, minimum, maximum, hasBounds);
	includeModelBounds(cityBounds, rotatingModel, minimum, maximum, hasBounds);
	includeModelBounds(groundBounds, groundModel, minimum, maximum, hasBounds);
	includeModelBounds(terrainBounds, groundModel, minimum, maximum, hasBounds);
}

std::vector<float> computeCascadeBlendWidths(const std::vector<float>& splits) {
	const float cameraNearPlane = 0.1f;
	std::vector<float> blendWidths(CASCADE_COUNT, 0.0f);

	for (int cascade = 0; cascade < CASCADE_COUNT - 1; cascade++) {
		float previousSplit = cascade == 0 ? cameraNearPlane : splits[cascade - 1];
		float currentWidth = splits[cascade] - previousSplit;
		float nextWidth = splits[cascade + 1] - splits[cascade];
		blendWidths[cascade] = glm::min(currentWidth, nextWidth) * CASCADE_BLEND_FRACTION;
	}

	return blendWidths;
}

glm::mat4 computeLightSpaceTrMatrix(
	const DirectionalLight& light,
	float cascadeNear,
	float cascadeFar,
	const glm::vec3& sceneMinimum,
	const glm::vec3& sceneMaximum) {
	glm::mat4 inverseView = glm::inverse(view);
	glm::vec3 cameraPosition = glm::vec3(inverseView[3]);
	glm::vec3 cameraRight = glm::normalize(glm::vec3(inverseView[0]));
	glm::vec3 cameraUp = glm::normalize(glm::vec3(inverseView[1]));
	glm::vec3 cameraForward = -glm::normalize(glm::vec3(inverseView[2]));

	float aspectRatio = (float)retina_width / (float)retina_height;
	float tangent = std::tan(glm::radians(fov) * 0.5f);
	float nearHeight = tangent * cascadeNear;
	float nearWidth = nearHeight * aspectRatio;
	float farHeight = tangent * cascadeFar;
	float farWidth = farHeight * aspectRatio;
	glm::vec3 nearCenter = cameraPosition + cameraForward * cascadeNear;
	glm::vec3 farCenter = cameraPosition + cameraForward * cascadeFar;
	glm::vec3 frustumCorners[8];

	int corner = 0;
	for (int side = -1; side <= 1; side += 2) {
		for (int up = -1; up <= 1; up += 2) {
			frustumCorners[corner++] = nearCenter + cameraRight * (nearWidth * side) + cameraUp * (nearHeight * up);
			frustumCorners[corner++] = farCenter + cameraRight * (farWidth * side) + cameraUp * (farHeight * up);
		}
	}

	glm::vec3 center(0.0f);
	for (int index = 0; index < 8; index++)
		center += frustumCorners[index];
	center /= 8.0f;

	float radius = 0.0f;
	for (int index = 0; index < 8; index++)
		radius = glm::max(radius, glm::length(frustumCorners[index] - center));
	radius = std::ceil(radius);

	glm::vec3 lightDirection = glm::normalize(glm::mat3(lightRotation) * light.direction);
	glm::vec3 lightUp(0.0f, 1.0f, 0.0f);
	if (std::abs(glm::dot(lightDirection, lightUp)) > 0.99f)
		lightUp = glm::vec3(1.0f, 0.0f, 0.0f);

	float lightDistance = radius + 50.0f;
	for (int x = 0; x < 2; x++) {
		for (int y = 0; y < 2; y++) {
			for (int z = 0; z < 2; z++) {
				glm::vec3 sceneCorner(
					x == 0 ? sceneMinimum.x : sceneMaximum.x,
					y == 0 ? sceneMinimum.y : sceneMaximum.y,
					z == 0 ? sceneMinimum.z : sceneMaximum.z);
				lightDistance = glm::max(
					lightDistance,
					glm::dot(sceneCorner - center, lightDirection) + 50.0f);
			}
		}
	}

	glm::mat4 lightView = glm::lookAt(center + lightDirection * lightDistance, center, lightUp);
	glm::vec3 firstCornerInLightSpace = glm::vec3(lightView * glm::vec4(frustumCorners[0], 1.0f));
	glm::vec3 minimum = firstCornerInLightSpace;
	glm::vec3 maximum = firstCornerInLightSpace;

	for (int index = 1; index < 8; index++) {
		glm::vec3 cornerInLightSpace = glm::vec3(lightView * glm::vec4(frustumCorners[index], 1.0f));
		minimum = glm::min(minimum, cornerInLightSpace);
		maximum = glm::max(maximum, cornerInLightSpace);
	}

	for (int x = 0; x < 2; x++) {
		for (int y = 0; y < 2; y++) {
			for (int z = 0; z < 2; z++) {
				glm::vec3 sceneCorner(
					x == 0 ? sceneMinimum.x : sceneMaximum.x,
					y == 0 ? sceneMinimum.y : sceneMaximum.y,
					z == 0 ? sceneMinimum.z : sceneMaximum.z);
				glm::vec3 cornerInLightSpace = glm::vec3(lightView * glm::vec4(sceneCorner, 1.0f));
				minimum.z = glm::min(minimum.z, cornerInLightSpace.z);
				maximum.z = glm::max(maximum.z, cornerInLightSpace.z);
			}
		}
	}

	const float depthPadding = 50.0f;
	float nearPlane = glm::max(0.1f, -maximum.z - depthPadding);
	float farPlane = glm::max(nearPlane + 1.0f, -minimum.z + depthPadding);
	glm::mat4 lightProjection = glm::ortho(
		minimum.x,
		maximum.x,
		minimum.y,
		maximum.y,
		nearPlane,
		farPlane);

	return lightProjection * lightView;
}

std::vector<glm::vec4> getFrustumPlanes(const glm::mat4& clipMatrix) {
	std::vector<glm::vec4> planes;
	planes.reserve(6);

	for (int axis = 0; axis < 3; axis++) {
		glm::vec4 row(
			clipMatrix[0][axis],
			clipMatrix[1][axis],
			clipMatrix[2][axis],
			clipMatrix[3][axis]);
		glm::vec4 fourthRow(
			clipMatrix[0][3],
			clipMatrix[1][3],
			clipMatrix[2][3],
			clipMatrix[3][3]);

		glm::vec4 positivePlane = fourthRow + row;
		glm::vec4 negativePlane = fourthRow - row;
		float positiveLength = glm::length(glm::vec3(positivePlane));
		float negativeLength = glm::length(glm::vec3(negativePlane));
		if (positiveLength > 0.0f)
			planes.push_back(positivePlane / positiveLength);
		if (negativeLength > 0.0f)
			planes.push_back(negativePlane / negativeLength);
	}

	return planes;
}

bool isModelInViewFrustum(
	const ModelBounds& bounds,
	const glm::mat4& modelMatrix,
	const std::vector<glm::vec4>& frustumPlanes) {
	if (!bounds.valid)
		return true;

	for (size_t planeIndex = 0; planeIndex < frustumPlanes.size(); planeIndex++) {
		bool hasCornerInside = false;
		const glm::vec4& plane = frustumPlanes[planeIndex];

		for (int x = 0; x < 2 && !hasCornerInside; x++) {
			for (int y = 0; y < 2 && !hasCornerInside; y++) {
				for (int z = 0; z < 2; z++) {
					glm::vec3 corner(
						x == 0 ? bounds.minimum.x : bounds.maximum.x,
						y == 0 ? bounds.minimum.y : bounds.maximum.y,
						z == 0 ? bounds.minimum.z : bounds.maximum.z);
					glm::vec3 worldCorner = glm::vec3(modelMatrix * glm::vec4(corner, 1.0f));
					if (glm::dot(glm::vec3(plane), worldCorner) + plane.w >= 0.0f) {
						hasCornerInside = true;
						break;
					}
				}
			}
		}

		if (!hasCornerInside)
			return false;
	}

	return true;
}

void drawObjects(
	gps::Shader shader,
	bool depthPass,
	float animationTime,
	const std::vector<glm::vec4>& frustumPlanes,
	const std::vector<glm::vec4>& grassFrustumPlanes) {
		
	shader.useShaderProgram();
	glUniform1i(glGetUniformLocation(shader.shaderProgram, "isInstancedGrass"), 0);
	
	model = glm::rotate(glm::mat4(1.0f), glm::radians(angleY), glm::vec3(0.0f, 1.0f, 0.0f));
	glUniformMatrix4fv(glGetUniformLocation(shader.shaderProgram, "model"), 1, GL_FALSE, glm::value_ptr(model));

	if (!depthPass) {
		normalMatrix = glm::mat3(glm::inverseTranspose(view * model));
		glUniformMatrix3fv(normalMatrixLoc, 1, GL_FALSE, glm::value_ptr(normalMatrix));
	}
	if (depthPass || isModelInViewFrustum(nanosuitBounds, model, frustumPlanes))
		nanosuit.Draw(shader);
	if (depthPass || isModelInViewFrustum(cityBounds, model, frustumPlanes))
		oras.Draw(shader);

	model = glm::translate(glm::mat4(1.0f), glm::vec3(0.0f, -1.0f, 0.0f));
	model = glm::scale(model, glm::vec3(0.5f));
	glUniformMatrix4fv(glGetUniformLocation(shader.shaderProgram, "model"), 1, GL_FALSE, glm::value_ptr(model));

	if (!depthPass) {
		normalMatrix = glm::mat3(glm::inverseTranspose(view * model));
		glUniformMatrix3fv(normalMatrixLoc, 1, GL_FALSE, glm::value_ptr(normalMatrix));
	}
	if (depthPass || isModelInViewFrustum(groundBounds, model, frustumPlanes))
		ground.Draw(shader);
	if (depthPass || isModelInViewFrustum(terrainBounds, model, frustumPlanes))
		teren.Draw(shader);

	if (!depthPass) {
		model = glm::mat4(1.0f);
		glUniformMatrix4fv(glGetUniformLocation(shader.shaderProgram, "model"), 1, GL_FALSE, glm::value_ptr(model));
		normalMatrix = glm::mat3(glm::inverseTranspose(view));
		glUniformMatrix3fv(normalMatrixLoc, 1, GL_FALSE, glm::value_ptr(normalMatrix));
	}

	bool cullingWasEnabled = glIsEnabled(GL_CULL_FACE) == GL_TRUE;
	glDisable(GL_CULL_FACE);
	drawGrass(shader, animationTime, grassFrustumPlanes, !depthPass);
	if (cullingWasEnabled)
		glEnable(GL_CULL_FACE);

}

void renderScene() {

	lightRotation = glm::rotate(glm::mat4(1.0f), glm::radians(lightAngle), glm::vec3(0.0f, 1.0f, 0.0f));
	view = myCamera.getViewMatrix();
	std::vector<glm::vec4> viewFrustumPlanes = getFrustumPlanes(projection * view);
	float animationTime = (float)glfwGetTime();
	if (grassEnabled)
		updateGrassPatch(glm::vec3(glm::inverse(view)[3]));
	std::vector<float> cascadeSplits = computeCascadeSplits();
	std::vector<float> cascadeBlendWidths = computeCascadeBlendWidths(cascadeSplits);
	glm::vec3 sceneMinimum;
	glm::vec3 sceneMaximum;
	computeSceneBounds(sceneMinimum, sceneMaximum);
	std::vector<glm::mat4> lightSpaceMatrices(MAX_DIRECTIONAL_LIGHTS * CASCADE_COUNT);

	for (int lightIndex = 0; lightIndex < (int)directionalLights.size(); lightIndex++) {
		for (int cascade = 0; cascade < CASCADE_COUNT; cascade++) {
			int matrixIndex = lightIndex * CASCADE_COUNT + cascade;
			float cascadeNear = cascade == 0
				? 0.1f
				: cascadeSplits[cascade - 1] - cascadeBlendWidths[cascade - 1];
			float cascadeFar = cascadeSplits[cascade] +
				(cascade < CASCADE_COUNT - 1 ? cascadeBlendWidths[cascade] : 0.0f);
			lightSpaceMatrices[matrixIndex] = computeLightSpaceTrMatrix(
				directionalLights[lightIndex],
				cascadeNear,
				cascadeFar,
				sceneMinimum,
				sceneMaximum);
		}
	}

	// depth maps creation pass
	depthMapShader.useShaderProgram();
	glViewport(0,0,SHADOW_WIDTH,SHADOW_HEIGHT);
	glBindFramebuffer(GL_FRAMEBUFFER, shadowMapFBO);
	glDisable(GL_CULL_FACE);
	for (int lightIndex = 0; lightIndex < (int)directionalLights.size(); lightIndex++) {
		for (int cascade = 0; cascade < CASCADE_COUNT; cascade++) {
			int layer = lightIndex * CASCADE_COUNT + cascade;

			glFramebufferTextureLayer(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, depthMapTexture, 0, layer);
			glClear(GL_DEPTH_BUFFER_BIT);
			glUniformMatrix4fv(
				glGetUniformLocation(depthMapShader.shaderProgram, "lightSpaceTrMatrix"),
				1,
				GL_FALSE,
				glm::value_ptr(lightSpaceMatrices[layer]));
			std::vector<glm::vec4> cascadeFrustumPlanes = getFrustumPlanes(lightSpaceMatrices[layer]);
			drawObjects(
				depthMapShader,
				true,
				animationTime,
				viewFrustumPlanes,
				cascadeFrustumPlanes);
		}
	}
	glEnable(GL_CULL_FACE);
	glBindFramebuffer(GL_FRAMEBUFFER, 0);

	// render depth map on screen - toggled with the M key
	if (showDepthMap) {
		glViewport(0, 0, retina_width, retina_height);

		glClear(GL_COLOR_BUFFER_BIT);

		screenQuadShader.useShaderProgram();

		//bind the depth map
		glActiveTexture(GL_TEXTURE0);
		glBindTexture(GL_TEXTURE_2D_ARRAY, depthMapTexture);
		glUniform1i(glGetUniformLocation(screenQuadShader.shaderProgram, "depthMap"), 0);
		glUniform1i(glGetUniformLocation(screenQuadShader.shaderProgram, "depthLayer"), 0);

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

		glUniformMatrix4fv(viewLoc, 1, GL_FALSE, glm::value_ptr(view));
		glUniform1i(
			glGetUniformLocation(myCustomShader.shaderProgram, "directionalLightCount"),
			(int)directionalLights.size());
		glUniform1i(
			glGetUniformLocation(myCustomShader.shaderProgram, "showCascadeColors"),
			showCascadeColors ? 1 : 0);
		glUniform1fv(
			glGetUniformLocation(myCustomShader.shaderProgram, "cascadePlaneDistances[0]"),
			CASCADE_COUNT,
			cascadeSplits.data());
		glUniform1fv(
			glGetUniformLocation(myCustomShader.shaderProgram, "cascadeBlendWidths[0]"),
			CASCADE_COUNT,
			cascadeBlendWidths.data());

		for (int lightIndex = 0; lightIndex < (int)directionalLights.size(); lightIndex++) {
			std::string lightDirectionName = "lightDirs[" + std::to_string(lightIndex) + "]";
			std::string lightColorName = "lightColors[" + std::to_string(lightIndex) + "]";
			glm::vec3 lightDirectionEye = glm::inverseTranspose(glm::mat3(view * lightRotation)) *
				directionalLights[lightIndex].direction;
			glUniform3fv(
				glGetUniformLocation(myCustomShader.shaderProgram, lightDirectionName.c_str()),
				1,
				glm::value_ptr(lightDirectionEye));
			glUniform3fv(
				glGetUniformLocation(myCustomShader.shaderProgram, lightColorName.c_str()),
				1,
				glm::value_ptr(directionalLights[lightIndex].color));

			for (int cascade = 0; cascade < CASCADE_COUNT; cascade++) {
				int matrixIndex = lightIndex * CASCADE_COUNT + cascade;
				std::string matrixName = "lightSpaceTrMatrices[" + std::to_string(matrixIndex) + "]";
				glUniformMatrix4fv(
					glGetUniformLocation(myCustomShader.shaderProgram, matrixName.c_str()),
					1,
					GL_FALSE,
					glm::value_ptr(lightSpaceMatrices[matrixIndex]));
			}
		}

		//bind the shadow map
		glActiveTexture(GL_TEXTURE3);
		glBindTexture(GL_TEXTURE_2D_ARRAY, depthMapTexture);
		glUniform1i(glGetUniformLocation(myCustomShader.shaderProgram, "shadowMap"), 3);

		drawObjects(
			myCustomShader,
			false,
			animationTime,
			viewFrustumPlanes,
			viewFrustumPlanes);

		//draw a white cube around the light

		lightShader.useShaderProgram();

		glUniformMatrix4fv(glGetUniformLocation(lightShader.shaderProgram, "view"), 1, GL_FALSE, glm::value_ptr(view));

		for (int lightIndex = 0; lightIndex < (int)directionalLights.size(); lightIndex++) {
			model = lightRotation;
			model = glm::translate(model, 1.0f * directionalLights[lightIndex].direction);
			model = glm::scale(model, glm::vec3(0.05f, 0.05f, 0.05f));
			glUniformMatrix4fv(
				glGetUniformLocation(lightShader.shaderProgram, "model"),
				1,
				GL_FALSE,
				glm::value_ptr(model));
			lightCube.Draw(lightShader);
		}
	}


}

void cleanup() {
	glDeleteTextures(1, &grassTexture);
	glDeleteVertexArrays(1, &grassVertexArray);
	glDeleteVertexArrays(1, &visibleGrassVertexArray);
	glDeleteBuffers(1, &grassVertexBuffer);
	glDeleteBuffers(1, &grassInstanceBuffer);
	glDeleteBuffers(1, &visibleGrassInstanceBuffer);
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
	initializeGrass();
	initShaders();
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
