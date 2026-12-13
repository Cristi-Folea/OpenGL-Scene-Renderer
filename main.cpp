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

#include "Shader.hpp"
#include "Skybox.hpp"
#include "Bloom.hpp"
#include "Model3D.hpp"
#include "Camera.hpp"

#include <iostream>

// WINDOW:
int glWindowWidth = 800;
int glWindowHeight = 600;
int retina_width, retina_height;
GLFWwindow* glWindow = NULL;

glm::mat4 view;
glm::mat4 projection;
const float NEAR_PLANE = 0.1f;
const float FAR_PLANE = 1000.0f;
const float TERRAIN_SCALE = 0.5f;
const float TERRAIN_OFFSET_Y = -5.47f;
float carAngle = 1.5f;
float lightAngle = 0.0f;
gps::Skybox skybox;
gps::Bloom bloom;
bool isNight = false;
float nightFactor = 0.0f;
const float TRANSITION_SECONDS = 5.0f;

// RENDERER:
bool wireframeMode = false;

// CAMERA:
gps::Camera camera(
				glm::vec3(0.0f, 2.0f, 5.5f),
				glm::vec3(0.0f, 0.0f, 0.0f),
				glm::vec3(0.0f, 1.0f, 0.0f));
const float INITIAL_CAMERA_SPEED = 100.0f;
float cameraSpeed = INITIAL_CAMERA_SPEED;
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

// SHADERS:
gps::Shader sceneShader;
gps::Shader shadowShader;

// SHADOWS:
GLuint shadowMapFBO; // buffer de shadow maps
GLuint depthMapTexture; // textura pentru shadow maps
const unsigned int SHADOW_WIDTH = 2048;
const unsigned int SHADOW_HEIGHT = 2048;
const int CASCADE_COUNT = 4;
const float cascadeEnd[CASCADE_COUNT] = {15.0f, 60.0f, 250.0f, FAR_PLANE};
glm::mat4 lightMatrices[CASCADE_COUNT]; // matricile de lumini pentru fiecare cascada
float depthPerTexel[CASCADE_COUNT];
bool showCascades = false;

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

gps::Model3D car;
gps::Model3D terrain;
gps::Model3D restaurant;

GLuint whiteTexture = 0;

bool initObjects() {
    const GLubyte white[] = {255, 255, 255, 255};
    glGenTextures(1, &whiteTexture);
    glBindTexture(GL_TEXTURE_2D, whiteTexture);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, 1, 1, 0, GL_RGBA, GL_UNSIGNED_BYTE, white);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glBindTexture(GL_TEXTURE_2D, 0);
    return car.LoadModel(OBJECTS_PATH "nanosuit/Mercedes_Benz.obj") &&
           terrain.LoadModel(OBJECTS_PATH "terenv2/terenv2.obj") &&
           restaurant.LoadModel(OBJECTS_PATH "terenv2/rest.obj");
}

void updateProjection() {
    float aspectRatio = (float)retina_width / retina_height;
    projection = glm::perspective(glm::radians(fov), aspectRatio, NEAR_PLANE, FAR_PLANE);
    sceneShader.useShaderProgram();
    sceneShader.setMat4("projection", projection);
}

void frameBufferResizeCallback(GLFWwindow* window, int width, int height) {
    if (width == 0 || height == 0)
        return;

    retina_width = width;
    retina_height = height;
    glViewport(0, 0, width, height);
    updateProjection();
}

void keyboardCallback(GLFWwindow* window, int key, int scancode, int action, int mode) {
	if (key == GLFW_KEY_ESCAPE && action == GLFW_PRESS)
		glfwSetWindowShouldClose(window, GL_TRUE);

	if (key == GLFW_KEY_T && action == GLFW_PRESS)
        isNight = !isNight;

    if (key == GLFW_KEY_M && action == GLFW_PRESS)
        showCascades = !showCascades;

    if (key == GLFW_KEY_I && action == GLFW_PRESS)
		wireframeMode = !wireframeMode;
	if (key == GLFW_KEY_LEFT_SHIFT) {
		if (action == GLFW_PRESS)
			cameraSpeed = 2 * INITIAL_CAMERA_SPEED;
		else
			cameraSpeed = INITIAL_CAMERA_SPEED;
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

	camera.rotate(xoffset,yoffset);

}

void scrollCallback(GLFWwindow* window, double xoffset, double yoffset) {
    fov = glm::clamp(fov - (float)yoffset, 1.0f, 90.0f);
    updateProjection();
}

void processMovement()
{
	if (pressedKeys[GLFW_KEY_Q]) {
		carAngle -= 1.0f;
	}

	if (pressedKeys[GLFW_KEY_E]) {
		carAngle += 1.0f;
	}

	if (pressedKeys[GLFW_KEY_J]) {
		lightAngle -= 1.0f;
	}

	if (pressedKeys[GLFW_KEY_L]) {
		lightAngle += 1.0f;
	}

	if (pressedKeys[GLFW_KEY_W]) {
		camera.move(gps::MOVE_FORWARD, cameraSpeed);
	}

	if (pressedKeys[GLFW_KEY_S]) {
		camera.move(gps::MOVE_BACKWARD, cameraSpeed);
	}

	if (pressedKeys[GLFW_KEY_A]) {
		camera.move(gps::MOVE_LEFT, cameraSpeed);
	}

	if (pressedKeys[GLFW_KEY_D]) {
		camera.move(gps::MOVE_RIGHT, cameraSpeed);
	}
	if (pressedKeys[GLFW_KEY_SPACE]) {
		camera.move(gps::MOVE_UP, cameraSpeed);
	}
	if (pressedKeys[GLFW_KEY_LEFT_CONTROL]) {
		camera.move(gps::MOVE_DOWN, cameraSpeed);
	}

	camera.update(deltaTime);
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
	glfwSetInputMode(glWindow, GLFW_CURSOR, GLFW_CURSOR_DISABLED);
	glfwSetScrollCallback(glWindow, scrollCallback);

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

void initShaders() {
    sceneShader.loadShader(SHADERS_PATH "shaderStart.vert", SHADERS_PATH "shaderStart.frag");
    shadowShader.loadShader(SHADERS_PATH "depthMap.vert", SHADERS_PATH "depthMap.frag");

    shadowShader.useShaderProgram();
    shadowShader.setInt("diffuseTexture", 0);

    sceneShader.useShaderProgram();
    sceneShader.setInt("diffuseTexture", 0);
    sceneShader.setInt("specularTexture", 1);
    sceneShader.setInt("emissionTexture", 2);
    sceneShader.setInt("shadowMap", 3);
    sceneShader.setFloatArray("cascadeEnd[0]", cascadeEnd, CASCADE_COUNT);
}

bool initFBO() {
    // Each layer stores the depth map for one camera range.
    glGenTextures(1, &depthMapTexture);
    glBindTexture(GL_TEXTURE_2D_ARRAY, depthMapTexture);
    glTexImage3D(GL_TEXTURE_2D_ARRAY, 0, GL_DEPTH_COMPONENT, SHADOW_WIDTH, SHADOW_HEIGHT,
                 CASCADE_COUNT, 0, GL_DEPTH_COMPONENT, GL_FLOAT, nullptr);
    glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_BORDER);
    glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_BORDER);
    float border[] = {1, 1, 1, 1};
    glTexParameterfv(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_BORDER_COLOR, border);

    glGenFramebuffers(1, &shadowMapFBO);
    glBindFramebuffer(GL_FRAMEBUFFER, shadowMapFBO);
    glFramebufferTextureLayer(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, depthMapTexture, 0, 0);
    glDrawBuffer(GL_NONE);
    glReadBuffer(GL_NONE);

    bool complete = glCheckFramebufferStatus(GL_FRAMEBUFFER) == GL_FRAMEBUFFER_COMPLETE;
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    return complete;
}

// calculeaza matrice de transformare in spatiul luminii per cascada
void updateCascade(int i, const glm::mat4& lightView, const glm::mat4& cameraToLight) {

    float start = NEAR_PLANE;
    if (i > 0)
        start = cascadeEnd[i - 1] * 0.9f;
    float end = cascadeEnd[i];
    float middle = (start + end) / 2.0f;

    // Sfera cuprinde cascada si isi pastreaza raza la rotirea camerei.
    float halfWidth = end / projection[0][0];
    float halfHeight = end / projection[1][1];
    float radius = glm::length(glm::vec3(halfWidth, halfHeight, end - middle));

    glm::vec4 center = cameraToLight * glm::vec4(0, 0, -middle, 1);
    float texel = 2.0f * radius / SHADOW_WIDTH;
    float nearPlane = -center.z - radius;
    float farPlane = -center.z + radius;
    depthPerTexel[i] = texel / (farPlane - nearPlane);
    glm::mat4 lightProjection = glm::ortho(center.x - radius, center.x + radius,
                                           center.y - radius, center.y + radius,
                                           nearPlane, farPlane);
    lightMatrices[i] = lightProjection * lightView;
}

void drawObject(gps::Model3D& object, gps::Shader& shader, const glm::mat4& model, bool depthPass) {
    shader.setMat4("model", model);
    if (!depthPass) {
        glm::mat3 normalMatrix = glm::inverseTranspose(glm::mat3(view * model));
        shader.setMat3("normalMatrix", normalMatrix);
    }
    object.Draw(shader, whiteTexture, depthPass);
}

glm::mat4 getCarModel() {
    return glm::rotate(glm::mat4(1.0f), glm::radians(carAngle), glm::vec3(0, 1, 0));
}

void drawObjects(gps::Shader& shader, bool depthPass) {
    drawObject(car, shader, getCarModel(), depthPass);

    // Keep the road level with the tires and the restaurant aligned with the terrain.
    glm::mat4 environment(1.0f);
    environment = glm::translate(environment, glm::vec3(0, TERRAIN_OFFSET_Y, 0));
    environment = glm::scale(environment, glm::vec3(TERRAIN_SCALE));
    drawObject(terrain, shader, environment, depthPass);
    drawObject(restaurant, shader, environment, depthPass);
}

void renderShadowPass(const glm::vec3& direction) {
    glm::mat4 lightView = glm::lookAt(glm::vec3(0), -direction, glm::vec3(0, 1, 0));
    glm::mat4 cameraToLight = lightView * glm::inverse(view);

    glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
    shadowShader.useShaderProgram();
    glViewport(0, 0, SHADOW_WIDTH, SHADOW_HEIGHT);
    glBindFramebuffer(GL_FRAMEBUFFER, shadowMapFBO);
    for (int i = 0; i < CASCADE_COUNT; i++) {
        updateCascade(i, lightView, cameraToLight);
        glFramebufferTextureLayer(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, depthMapTexture, 0, i);
        glClear(GL_DEPTH_BUFFER_BIT);
        shadowShader.setMat4("lightSpaceTrMatrix", lightMatrices[i]);
        drawObjects(shadowShader, true);
    }
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
}

void renderMainPass(const glm::vec3& direction) {
    glViewport(0, 0, retina_width, retina_height);
    glPolygonMode(GL_FRONT_AND_BACK, wireframeMode ? GL_LINE : GL_FILL);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    sceneShader.useShaderProgram();
    // Fade direct light near the horizon before switching the shadow direction.
    float strength = glm::smoothstep(0.0f, 0.24f, direction.y);
    float daylight = glm::smoothstep(0.0f, 0.5f, direction.y);
    glm::vec3 lightColor = glm::mix(glm::vec3(1.0f, 0.32f, 0.09f),
                                   glm::vec3(1.0f, 0.96f, 0.86f), daylight);
    if (nightFactor > 0.5f)
        lightColor = glm::vec3(0.09f, 0.14f, 0.25f);

    glm::vec3 ambient = glm::mix(glm::vec3(0.21f, 0.22f, 0.25f),
                                glm::vec3(0.023f, 0.036f, 0.072f), nightFactor);
    sceneShader.setFloat("nightLights", glm::smoothstep(0.35f, 0.68f, nightFactor));
    sceneShader.setMat4("worldToCar", glm::inverse(getCarModel()));
    sceneShader.setVec3("ambientColor", ambient);
    sceneShader.setVec3("lightColor", lightColor * strength);
    sceneShader.setMat4("view", view);
    sceneShader.setVec3("lightDir", glm::mat3(view) * direction);
    sceneShader.setMat4Array("lightMatrices[0]", lightMatrices, CASCADE_COUNT);
    sceneShader.setFloatArray("depthPerTexel[0]", depthPerTexel, CASCADE_COUNT);
    sceneShader.setBool("showCascades", showCascades);

    glActiveTexture(GL_TEXTURE3);
    glBindTexture(GL_TEXTURE_2D_ARRAY, depthMapTexture);
    drawObjects(sceneShader, false);
}

void updateDayNight() {
    float step = deltaTime / TRANSITION_SECONDS;
    if (isNight)
        nightFactor += step;
    else
        nightFactor -= step;
    nightFactor = glm::clamp(nightFactor, 0.0f, 1.0f);
}

glm::vec3 getSunDirection() {
    float elevation = glm::radians(35.0f - 70.0f * nightFactor);
    float angle = glm::radians(lightAngle);
    return glm::vec3(glm::sin(angle) * glm::cos(elevation),
                     glm::sin(elevation),
                     glm::cos(angle) * glm::cos(elevation));
}

void renderScene() {
    view = camera.getViewMatrix();
    updateDayNight();
    glm::vec3 sun = getSunDirection();
    glm::vec3 direction = sun;
    if (sun.y < 0.0f)
        direction = -sun;

    renderShadowPass(direction);
    renderMainPass(direction);
    skybox.draw(view, projection, sun, nightFactor);
    if (!showCascades && !wireframeMode)
        bloom.draw(retina_width, retina_height, 0.58f * glm::smoothstep(0.45f, 0.85f, nightFactor));
}

void cleanup() {
    car.cleanup();
    terrain.cleanup();
    restaurant.cleanup();
    glUseProgram(0);
    bloom.cleanup();
    skybox.cleanup();
    sceneShader.cleanup();
    shadowShader.cleanup();
    glDeleteTextures(1, &whiteTexture);
	glDeleteTextures(1, &depthMapTexture);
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
    if (!initObjects()) {
        cleanup();
        return 1;
    }
	initShaders();
	updateProjection();
    bloom.init();
    if (!skybox.init()) {
        std::cerr << "Could not load skybox textures" << std::endl;
        cleanup();
        return 1;
    }
    if (!initFBO()) {
        std::cerr << "Shadow framebuffer is incomplete" << std::endl;
        cleanup();
        return 1;
    }

	glCheckError();

	lastFrame = glfwGetTime();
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
