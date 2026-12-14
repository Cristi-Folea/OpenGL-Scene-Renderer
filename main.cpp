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

#include <GLFW/glfw3.h>

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

#include "Shader.hpp"
#include "Skybox.hpp"
#include "Bloom.hpp"
#include "Model3D.hpp"
#include "Camera.hpp"

#include <iostream>
#include <iterator>

#define SCENE_SCALE 0.5f
constexpr float GRASS_DENSITY = 4.0f; // fire pe unitatea de suprafata
#define LIFT_SECONDS 5.0f
#define TRANSITION_SECONDS 5.0f // zi/noapte
#define SHADOW_WIDTH 2048
#define SHADOW_HEIGHT SHADOW_WIDTH
#define POINT_SHADOW_SIZE 512

// Centrele din OBJ, inainte de scalare.
const glm::vec3 cowCenter(50.5f, 31.92f, -3.13f);
const glm::vec3 shipCenter(-8.125f, 6.795f, 111.127f);
constexpr float beamFade = 0.6f; // secunde
constexpr float liftEnd = beamFade + LIFT_SECONDS;

// WINDOW:
int glWindowWidth = 800;
int glWindowHeight = 600;
int retina_width, retina_height;
GLFWwindow* glWindow = NULL;

glm::mat4 view;
glm::mat4 projection;
constexpr float cameraNear = 0.1f;

float lightAngle = 0.0f; // grade
gps::Skybox skybox;
gps::Bloom bloom;
float liftTime = -1.0f; // Inainte de prima apasare pe B.
float beamStrength = 0.0f;
glm::vec3 shipPosition;
glm::mat4 flyingShipModel;
glm::mat4 cowModel;
gps::Shader beamShader;

bool fogEnabled = true;
GLuint emptyVAO = 0;

bool isNight = false;
float nightFactor = 0.0f;

// RENDERER:
enum class RenderMode { Smooth, Wireframe, Flat };
RenderMode renderMode = RenderMode::Smooth;

// CAMERA:
gps::Camera camera(
				glm::vec3(-30, 116, 178) * SCENE_SCALE,
				glm::vec3(-26, 19, 40) * SCENE_SCALE,
				glm::vec3(0.0f, 1.0f, 0.0f));
float cameraSpeed = INITIAL_CAMERA_SPEED;
float fov = INITIAL_FOV;
int tourFrame = -1; // -1 pentru control manual
float frameTime = 0.0f;

// TIMP:
float deltaTime = 0.0f;
float lastFrame = 0.0f;

//  MOUSE:
// Pune in centru mouse-ul la inceput de aplicatie
float lastX = glWindowWidth / 2.0f;
float lastY = glWindowHeight / 2.0f;
bool firstMouse = true;

// KEYBOARD:
bool pressedKeys[GLFW_KEY_LAST + 1];

// SHADERS:
gps::Shader sceneShader;
gps::Shader depthMapShader;
constexpr int shadowUnit = 3, pointShadowUnit = 4;

// Pozitii putin in fata sticlei
const glm::vec3 headlights[] = {
    {-106.44f, 30.55f, 47.13f}, {-109.93f, 30.39f, 55.28f},
    {-79.58f, 29.55f, 19.84f}, {-86.92f, 29.39f, 24.74f}
};
constexpr int headlightCount = std::size(headlights);
constexpr float headlightFar = 75.0f, ufoShadowFar = 240.0f; // unitati OBJ
GLuint pointShadowMaps = 0;
gps::Shader pointShadowShader;

GLuint shadowMapFBO; // buffer de shadow maps
GLuint depthMapTexture; // textura pentru shadow maps
const float cascadeEnd[] = {80.0f, 300.0f, 500.0f, FAR_PLANE};
constexpr int cascadeCount = std::size(cascadeEnd);
glm::mat4 lightSpaceTrMatrix[cascadeCount]; // matricile de lumini pentru fiecare cascada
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

gps::Model3D grass;
gps::Model3D cow;
gps::Model3D rocks;
gps::Model3D tablet;
gps::Model3D ground;
gps::Model3D mountain;
gps::Model3D trees;
gps::Model3D ufo;
gps::Model3D van1;
gps::Model3D van2;

GLuint whiteTexture = 0;

bool initObjects() {
    const GLubyte white[] = {255, 255, 255, 255};
    glGenTextures(1, &whiteTexture);
    glBindTexture(GL_TEXTURE_2D, whiteTexture);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, 1, 1, 0, GL_RGBA, GL_UNSIGNED_BYTE, white);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glBindTexture(GL_TEXTURE_2D, 0);
    return ground.LoadModel("../objects/project/Terrain/Teren_UFO.obj") &&
           mountain.LoadModel("../objects/project/Munte/Teren_UFO.obj") &&
           rocks.LoadModel("../objects/project/Rocks/Teren_UFO.obj") &&
           cow.LoadModel("../objects/project/Cow/Teren_UFO.obj") &&
           ufo.LoadModel("../objects/project/UFO/Teren_UFO.obj") &&
           van1.LoadModel("../objects/project/Van1/Teren_UFO.obj") &&
           van2.LoadModel("../objects/project/Van2/Teren_UFO.obj") &&
           tablet.LoadModel("../objects/project/Tablet/Teren_UFO.obj") &&
           trees.LoadModel("../objects/project/Trees/Teren_UFO.obj");
}

void updateProjection() {
    float aspectRatio = (float)retina_width / retina_height;
    projection = glm::perspective(glm::radians(fov), aspectRatio, cameraNear, FAR_PLANE);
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
    if (key == GLFW_KEY_ENTER && action == GLFW_PRESS) {
        if (tourFrame == -1) {
            tourFrame = 0;
            frameTime = 0.0f;
            liftTime = -1.0f;
        } else {
            tourFrame = -1;
        }
    }

	if (key == GLFW_KEY_ESCAPE && action == GLFW_PRESS)
		glfwSetWindowShouldClose(window, GL_TRUE);

	if (key == GLFW_KEY_T && action == GLFW_PRESS)
        isNight = !isNight;

    if (key == GLFW_KEY_B && action == GLFW_PRESS) {
        if (liftTime < 0.0f || liftTime >= liftEnd + beamFade)
            liftTime = 0.0f;
    }

    if (key == GLFW_KEY_G && action == GLFW_PRESS)
        fogEnabled = !fogEnabled;

    if (key == GLFW_KEY_M && action == GLFW_PRESS)
        showCascades = !showCascades;

    if (key == GLFW_KEY_I && action == GLFW_PRESS) {
        switch (renderMode) {
            case RenderMode::Smooth:    renderMode = RenderMode::Wireframe; break;
            case RenderMode::Wireframe: renderMode = RenderMode::Flat; break;
            case RenderMode::Flat:      renderMode = RenderMode::Smooth; break;
        }
    }
	if (key == GLFW_KEY_LEFT_SHIFT) {
		if (action == GLFW_PRESS)
			cameraSpeed = 2.0f * INITIAL_CAMERA_SPEED;
		else
			cameraSpeed = INITIAL_CAMERA_SPEED;
	}

	if (key >= 0 && key <= GLFW_KEY_LAST)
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

	xoffset *= MOUSE_SENSITIVITY;
	yoffset *= MOUSE_SENSITIVITY;

    if (tourFrame == -1)
        camera.rotate(xoffset, yoffset);

}

void scrollCallback(GLFWwindow* window, double xoffset, double yoffset) {
    fov = glm::clamp(fov - (float)yoffset, 1.0f, 90.0f);
    updateProjection();
}

void updateTour() {
    // Pozitia camerei si punctul spre care priveste, in coordonate OBJ.
    enum Action { None, Night, Abduction };
    struct Frame {
        glm::vec3 eye, target;
        Action onArrival = None;
    };
    static const Frame path[] = {
        {{-30, 116, 178}, {-26, 19, 40}},
        {{-47, 60, 78}, {-108, 33, 30}, Night},
        {{-54, 46, 19}, {-94, 33, 14}},
        {{5, 47, 37}, cowCenter, Abduction},
        {{110, 84, 53}, cowCenter + glm::vec3(0, 100, 0)},
        {{-30, 116, 178}, {-26, 19, 40}}
    };
    constexpr float seconds = 5.5f;
    frameTime += deltaTime;
    const Frame& from = path[tourFrame];
    const Frame& to = path[tourFrame + 1];
    float t = glm::smoothstep(0.0f, seconds, frameTime);
    glm::vec3 eye = glm::mix(from.eye, to.eye, t);
    glm::vec3 target = glm::mix(from.target, to.target, t);
    camera = gps::Camera(eye * SCENE_SCALE, target * SCENE_SCALE, glm::vec3(0, 1, 0));

    if (frameTime < seconds) return;

    if (to.onArrival == Night) isNight = true;
    if (to.onArrival == Abduction) liftTime = 0.0f;
    frameTime -= seconds;
    ++tourFrame;
    if (tourFrame == std::size(path) - 1) tourFrame = -1;
}

void processMovement()
{
	if (pressedKeys[GLFW_KEY_J]) {
		lightAngle -= 1.0f;
	}

	if (pressedKeys[GLFW_KEY_L]) {
		lightAngle += 1.0f;
	}

    if (tourFrame != -1) {
        updateTour();
        return;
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
    beamShader.loadShader("../shaders/beam.vert", "../shaders/beam.frag");
    glGenVertexArrays(1, &emptyVAO);
    sceneShader.loadShader("../shaders/shaderStart.vert", "../shaders/shaderStart.frag");
    pointShadowShader.loadShader("../shaders/depthMap.vert", "../shaders/headlightDepth.frag");
    pointShadowShader.useShaderProgram();
    pointShadowShader.setFloat("alphaCutoff", ALPHA_CUTOFF);
    pointShadowShader.setInt("diffuseTexture", diffuseUnit);

    depthMapShader.loadShader("../shaders/depthMap.vert", "../shaders/depthMap.frag");

    depthMapShader.useShaderProgram();
    depthMapShader.setFloat("alphaCutoff", ALPHA_CUTOFF);
    depthMapShader.setInt("diffuseTexture", diffuseUnit);

    sceneShader.useShaderProgram();
    sceneShader.setFloat("alphaCutoff", ALPHA_CUTOFF);
    sceneShader.setFloat("sceneScale", SCENE_SCALE);
    sceneShader.setVec3("shipCenter", shipCenter);
    sceneShader.setInt("diffuseTexture", diffuseUnit);
    sceneShader.setInt("specularTexture", specularUnit);
    sceneShader.setInt("emissionTexture", emissionUnit);
    sceneShader.setInt("shadowMap", shadowUnit);
    sceneShader.setInt("pointShadowMaps", pointShadowUnit);
    sceneShader.setFloat("ufoShadowFar", ufoShadowFar);
    sceneShader.setFloat("headlightFar", headlightFar);
    for (int i = 0; i < headlightCount; i++) {
        std::string name = "headlights[" + std::to_string(i) + "]";
        sceneShader.setVec3(name.c_str(), headlights[i]);
    }
    sceneShader.setFloatArray("cascadeEnd[0]", cascadeEnd, cascadeCount);
}

bool initFBO() {

    glGenTextures(1, &depthMapTexture);
    glBindTexture(GL_TEXTURE_2D_ARRAY, depthMapTexture);
    glTexImage3D(GL_TEXTURE_2D_ARRAY, 0, GL_DEPTH_COMPONENT, SHADOW_WIDTH, SHADOW_HEIGHT,
                 cascadeCount, 0, GL_DEPTH_COMPONENT, GL_FLOAT, nullptr);
    glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_BORDER);
    glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_BORDER);
    float borderColor[] = {1, 1, 1, 1};
    glTexParameterfv(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_BORDER_COLOR, borderColor);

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
glm::mat4 computeLightSpaceTrMatrix(int i, const glm::mat4& lightView, const glm::mat4& cameraToLight) {

    float start = i == 0 ? cameraNear : cascadeEnd[i - 1];
    float end = cascadeEnd[i];
    float middle = (start + end) / 2.0f;

    // Sfera cuprinde cascada si isi pastreaza raza la rotirea camerei.
    float halfWidth = end / projection[0][0];
    float halfHeight = end / projection[1][1];
    float radius = glm::length(glm::vec3(halfWidth, halfHeight, end - middle));

    glm::vec4 center = cameraToLight * glm::vec4(0, 0, -middle, 1);
    float near_plane = -center.z - radius;
    float far_plane = -center.z + radius;
    glm::mat4 lightProjection = glm::ortho(center.x - radius, center.x + radius,
                                           center.y - radius, center.y + radius,
                                           near_plane, far_plane);
    return lightProjection * lightView;
}

void drawObject(gps::Model3D& object, gps::Shader& shader, const glm::mat4& model, bool depthPass) {
    shader.setMat4("model", model);
    object.Draw(shader, whiteTexture, depthPass);
}

void updateAbduction() {
    if (liftTime >= 0.0f)
        liftTime += deltaTime;

    float lift = glm::smoothstep(beamFade, liftEnd, liftTime);
    beamStrength = glm::smoothstep(0.0f, beamFade, liftTime)
                 - glm::smoothstep(liftEnd, liftEnd + beamFade, liftTime);

    shipPosition = cowCenter;
    float hover = 1.8f * glm::sin(lastFrame * 1.4f);
    shipPosition.y += 100.0f + hover;


    glm::mat4 scene = glm::scale(glm::mat4(1.0f), glm::vec3(SCENE_SCALE));
    flyingShipModel = glm::translate(scene, shipPosition);
    flyingShipModel = glm::rotate(flyingShipModel, lastFrame * 0.35f, glm::vec3(0, 1, 0));
    flyingShipModel = glm::rotate(flyingShipModel, glm::radians(-21.0f), glm::vec3(0, 0, 1));
    flyingShipModel = glm::translate(flyingShipModel, -shipCenter);

    glm::vec3 position = glm::mix(cowCenter, shipPosition, lift);
    cowModel = glm::translate(scene, position);
    cowModel = glm::rotate(cowModel, glm::radians(24.0f) * lift, glm::vec3(0, 0, 1));
    cowModel = glm::translate(cowModel, -cowCenter);
}

void RenderTheScene(gps::Shader& shader, bool depthPass) {
    glm::mat4 model = glm::scale(glm::mat4(1.0f), glm::vec3(SCENE_SCALE));
    drawObject(ground, shader, model, depthPass);
    drawObject(mountain, shader, model, depthPass);
    drawObject(rocks, shader, model, depthPass);
    if (liftTime < liftEnd)
        drawObject(cow, shader, cowModel, depthPass);
    if (!depthPass) shader.setBool("isUfo", true);
    drawObject(ufo, shader, model, depthPass);
    drawObject(ufo, shader, flyingShipModel, depthPass);
    if (!depthPass) shader.setBool("isUfo", false);
    drawObject(van1, shader, model, depthPass);
    drawObject(van2, shader, model, depthPass);
    drawObject(tablet, shader, model, depthPass);
    // Frunzele sunt plane si trebuie vazute din ambele parti
    glDisable(GL_CULL_FACE);
    drawObject(trees, shader, model, depthPass);
    if (!depthPass) {
        shader.setBool("isGrass", true);
        drawObject(grass, shader, model, false);
        shader.setBool("isGrass", false);
    }
    glEnable(GL_CULL_FACE);
}

bool renderPointShadow(int index, glm::vec3 position, float farPlane) {
    // Ordinea fetelor OpenGL: +X, -X, +Y, -Y, +Z, -Z.
    const glm::vec3 directions[] = {
        {1,0,0}, {-1,0,0}, {0,1,0}, {0,-1,0}, {0,0,1}, {0,0,-1}
    };
    const glm::vec3 up[] = {
        {0,-1,0}, {0,-1,0}, {0,0,1}, {0,0,-1}, {0,-1,0}, {0,-1,0}
    };

    position *= SCENE_SCALE;
    farPlane *= SCENE_SCALE;
    glm::mat4 projection = glm::perspective(glm::radians(90.0f), 1.0f,
                                            0.1f * SCENE_SCALE, farPlane);
    pointShadowShader.useShaderProgram();
    pointShadowShader.setFloat("farPlane", farPlane);
    glViewport(0, 0, POINT_SHADOW_SIZE, POINT_SHADOW_SIZE);
    glBindFramebuffer(GL_FRAMEBUFFER, shadowMapFBO);
    pointShadowShader.setVec3("lightPosition", position);
    for (int face = 0; face < gps::cubemapFaces; face++) {
        int layer = index * gps::cubemapFaces + face;
        glFramebufferTextureLayer(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, pointShadowMaps, 0, layer);
        if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) {
            glBindFramebuffer(GL_FRAMEBUFFER, 0);
            return false;
        }
        glClear(GL_DEPTH_BUFFER_BIT);
        glm::mat4 lightView = glm::lookAt(position, position + directions[face], up[face]);
        pointShadowShader.setMat4("lightSpaceTrMatrix", projection * lightView);
        RenderTheScene(pointShadowShader, true);
    }
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    return true;
}

bool initPointShadows() {
    glGenTextures(1, &pointShadowMaps);
    glActiveTexture(GL_TEXTURE0 + pointShadowUnit);
    glBindTexture(GL_TEXTURE_CUBE_MAP_ARRAY, pointShadowMaps);
    glTexImage3D(GL_TEXTURE_CUBE_MAP_ARRAY, 0, GL_DEPTH_COMPONENT24,
                 POINT_SHADOW_SIZE, POINT_SHADOW_SIZE, (headlightCount + 1) * gps::cubemapFaces,
                 0, GL_DEPTH_COMPONENT, GL_FLOAT, nullptr);
    glTexParameteri(GL_TEXTURE_CUBE_MAP_ARRAY, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_CUBE_MAP_ARRAY, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_CUBE_MAP_ARRAY, GL_TEXTURE_COMPARE_MODE, GL_COMPARE_REF_TO_TEXTURE);
    glEnable(GL_TEXTURE_CUBE_MAP_SEAMLESS);

    for (int i = 0; i < headlightCount; i++)
        if (!renderPointShadow(i, headlights[i], headlightFar))
            return false;
    return true;
}

void renderShadowPass(const glm::vec3& lightDir) {
    glm::mat4 lightView = glm::lookAt(lightDir, glm::vec3(0.0f), glm::vec3(0.0f, 1.0f, 0.0f));
    glm::mat4 cameraToLight = lightView * glm::inverse(view);

    glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
    depthMapShader.useShaderProgram();
    glViewport(0, 0, SHADOW_WIDTH, SHADOW_HEIGHT);
    glBindFramebuffer(GL_FRAMEBUFFER, shadowMapFBO);
    // Pastreaza si obiectele dinspre lumina care arunca umbre in cascada.
    glEnable(GL_DEPTH_CLAMP);
    for (int i = 0; i < cascadeCount; i++) {
        lightSpaceTrMatrix[i] = computeLightSpaceTrMatrix(i, lightView, cameraToLight);
        glFramebufferTextureLayer(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, depthMapTexture, 0, i);
        glClear(GL_DEPTH_BUFFER_BIT);
        depthMapShader.setMat4("lightSpaceTrMatrix", lightSpaceTrMatrix[i]);
        RenderTheScene(depthMapShader, true);
    }
    glDisable(GL_DEPTH_CLAMP);
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
}

void renderMainPass(const glm::vec3& lightDir, const glm::vec3& fogColor, const glm::vec3& shipLight) {
    glViewport(0, 0, retina_width, retina_height);

	switch (renderMode) {
		case RenderMode::Flat: glPolygonMode(GL_FRONT_AND_BACK, GL_POINT); break;
		case RenderMode::Wireframe: glPolygonMode(GL_FRONT_AND_BACK, GL_LINE); break;
		case RenderMode::Smooth: glPolygonMode(GL_FRONT_AND_BACK, GL_FILL); break;
	}

    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    // Lumina scade pana la orizont, apoi creste din directia opusa.
    float strength = abs(1.0f - 2.0f * nightFactor);
    glm::vec3 lightColor = nightFactor < 0.5f ? glm::vec3(1.0f, 0.96f, 0.86f): glm::vec3(0.09f, 0.14f, 0.25f);
    glm::vec3 ambient = glm::mix(glm::vec3(0.21f, 0.22f, 0.25f), glm::vec3(0.023f, 0.036f, 0.072f), nightFactor);
    glActiveTexture(GL_TEXTURE0 + shadowUnit);
    glBindTexture(GL_TEXTURE_2D_ARRAY, depthMapTexture);
    glActiveTexture(GL_TEXTURE0 + pointShadowUnit);
    glBindTexture(GL_TEXTURE_CUBE_MAP_ARRAY, pointShadowMaps);

    sceneShader.useShaderProgram();
    sceneShader.setBool("flatShading", renderMode == RenderMode::Flat);
    sceneShader.setBool("fogEnabled", fogEnabled);
    sceneShader.setVec3("fogColor", fogColor);
    sceneShader.setFloat("vanLights", nightFactor);
    sceneShader.setFloat("time", lastFrame);
    sceneShader.setVec3("shipLight", shipLight);
    sceneShader.setFloat("beamStrength", beamStrength);
    sceneShader.setVec3("ambientColor", ambient);
    sceneShader.setVec3("lightColor", lightColor * strength);
    sceneShader.setMat4("view", view);
    sceneShader.setVec3("lightDir", lightDir);
    sceneShader.setVec3("cameraPosition", camera.getPosition());
    sceneShader.setMat4Array("lightSpaceTrMatrix[0]", lightSpaceTrMatrix, cascadeCount);
    sceneShader.setBool("showCascades", showCascades);
    RenderTheScene(sceneShader, false);
}

void updateDayNight() {
    float step = deltaTime / TRANSITION_SECONDS;
    nightFactor = glm::clamp(nightFactor + (isNight ? step : -step), 0.0f, 1.0f);
}

glm::vec3 getSunDirection() {
    float elevation = glm::radians(35.0f * (1.0f - 2.0f * nightFactor));
    float angle = glm::radians(lightAngle);
    return glm::vec3(glm::sin(angle) * glm::cos(elevation),
                     glm::sin(elevation),
                     glm::cos(angle) * glm::cos(elevation));
}

void drawBeam() {
    if (beamStrength <= 0.0f) return;

    beamShader.useShaderProgram();
    beamShader.setMat4("viewProjection", projection * view);
    beamShader.setVec3("top", shipPosition);
    beamShader.setFloat("bottom", cowCenter.y - 12.0f);
    beamShader.setFloat("sceneScale", SCENE_SCALE);
    beamShader.setFloat("strength", beamStrength);
    constexpr int beamSegments = 64;
    beamShader.setInt("segments", beamSegments);

    glEnable(GL_BLEND);
    glBlendFunc(GL_ONE, GL_ONE);
    glDepthMask(GL_FALSE);
    glDisable(GL_CULL_FACE);
    glBindVertexArray(emptyVAO);
    // Doua varfuri pe segment, plus prima pereche pentru inchiderea cercului.
    glDrawArrays(GL_TRIANGLE_STRIP, 0, 2 * (beamSegments + 1));
    glBindVertexArray(0);
    glEnable(GL_CULL_FACE);
    glDepthMask(GL_TRUE);
    glDisable(GL_BLEND);
}

void renderScene() {
    view = camera.getViewMatrix();
    updateDayNight();
    updateAbduction();
    glm::vec3 sun = getSunDirection();
    glm::vec3 lightDir = sun.y < 0.0f ? -sun : sun;

    renderShadowPass(lightDir);
    // Sursa se afla la 13 unitati sub centrul navei.
    glm::vec3 shipLight = shipPosition - glm::vec3(0, 13.0f, 0);
    if (!renderPointShadow(headlightCount, shipLight, ufoShadowFar)) {
        std::cerr << "UFO shadow framebuffer is incomplete" << std::endl;
        glfwSetWindowShouldClose(glWindow, GL_TRUE);
        return;
    }
    glm::vec3 fogColor = glm::mix(glm::vec3(0.52f, 0.65f, 0.78f), glm::vec3(0.016f, 0.033f, 0.069f), nightFactor);
    renderMainPass(lightDir, fogColor, shipLight);
    skybox.draw(view, projection, sun, nightFactor, fogEnabled ? &fogColor : nullptr);
    drawBeam();
    if (!showCascades && renderMode != RenderMode::Wireframe) {
        float bloomFactor = glm::smoothstep(0.2f, 0.85f, nightFactor);
        bloom.draw(retina_width, retina_height, BLOOM_INTENSITY * bloomFactor);
    }
}

void cleanup() {

    glUseProgram(0);
    glDeleteVertexArrays(1, &emptyVAO);
    beamShader.cleanup();
    sceneShader.cleanup();
    depthMapShader.cleanup();
    pointShadowShader.cleanup();
    glDeleteTextures(1, &pointShadowMaps);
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
    grass.generateGrass(ground, GRASS_DENSITY);
	initShaders();
	updateProjection();
    bloom.init();
    if (!skybox.init()) {
        std::cerr << "Could not load skybox textures" << std::endl;
        cleanup();
        return 1;
    }
    updateAbduction();
    if (!initFBO() || !initPointShadows()) {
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
