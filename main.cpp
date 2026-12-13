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
#define FIREFLY_COUNT 120
#define SCENE_SCALE 0.5f

// Centrele din OBJ, inainte de scalare
#define COW_CENTER glm::vec3(50.5f, 31.92f, -3.13f)
#define SHIP_CENTER glm::vec3(-8.125f, 6.795f, 111.127f)
#define SHIP_LEVEL_DEGREES -21.0f
#define HOVER_HEIGHT 100.0f
#define HOVER_AMPLITUDE 1.8f
#define HOVER_SPEED 1.4f   // radiani/secunda
#define SHIP_SPIN_SPEED 0.35f
#define COW_TILT_DEGREES 24.0f
#define BEAM_FADE_SECONDS 0.6f
#define LIFT_SECONDS 5.0f
#define LIFT_END (BEAM_FADE_SECONDS + LIFT_SECONDS)
#define BEAM_SEGMENTS 64
#define BEAM_BASE_OFFSET 12.0f
#define LIGHT_OFFSET 13.0f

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

// Fereastra si randare
#define INITIAL_WINDOW_WIDTH 800
#define INITIAL_WINDOW_HEIGHT 600
#define OPENGL_MAJOR_VERSION 4
#define OPENGL_MINOR_VERSION 1
#define MSAA_SAMPLES 4
#define VSYNC_INTERVAL 1
#define BACKGROUND_GRAY 0.3f

// WINDOW:
int glWindowWidth = INITIAL_WINDOW_WIDTH;
int glWindowHeight = INITIAL_WINDOW_HEIGHT;
int retina_width, retina_height;
GLFWwindow* glWindow = NULL;

glm::mat4 view;
glm::mat4 projection;

// Scena si rotatie (grade pe cadru)
#define INITIAL_LIGHT_ANGLE 0.0f
#define LIGHT_ROTATION_STEP 1.0f

float lightAngle = INITIAL_LIGHT_ANGLE;
gps::Skybox skybox;
gps::Bloom bloom;
float liftTime = -1.0f; // Inainte de prima apasare pe B.
float beamStrength = 0.0f;
glm::vec3 shipPosition;
glm::mat4 flyingShipModel;
glm::mat4 cowModel;
gps::Shader beamShader;

bool fogEnabled = true;
bool flashlight = false;
GLuint emptyVAO = 0;
gps::Shader fireflyShader;

bool isNight = false;
float nightFactor = 0.0f;

// RENDERER:
enum class RenderMode { Smooth, Wireframe, Flat };
RenderMode renderMode = RenderMode::Smooth;

// CAMERA:
gps::Camera camera(
				CAMERA_START_POSITION * SCENE_SCALE,
				CAMERA_START_TARGET * SCENE_SCALE,
				glm::vec3(0.0f, 1.0f, 0.0f));
float cameraSpeed = INITIAL_CAMERA_SPEED;
float fov = INITIAL_FOV;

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
gps::Shader shadowShader;

// Umbre: rezolutia unei fete si distantele pana la sfarsitul cascadelor
#define SHADOW_MAP_SIZE 2048
#define CASCADE_COUNT 4          // Acelasi numar in shaderStart.frag.
#define CASCADE_NEAR_END 15.0f
#define CASCADE_MIDDLE_END 60.0f
#define CASCADE_FAR_END 250.0f
#define CASCADE_BLEND_START 0.9f   // Ultimele 10% se suprapun.
#define SHADOW_TEXTURE_UNIT 3
#define HEADLIGHT_TEXTURE_UNIT 4
#define HEADLIGHT_COUNT 4
#define HEADLIGHT_MAP_SIZE 512
#define CUBE_FACE_FOV 90.0f
#define HEADLIGHT_NEAR 0.1f
#define HEADLIGHT_FAR 75.0f

// Pozitii putin in fata sticlei, in coordonatele OBJ.
const glm::vec3 headlights[HEADLIGHT_COUNT] = {
    {-106.44f, 30.55f, 47.13f}, {-109.93f, 30.39f, 55.28f},
    {-79.58f, 29.55f, 19.84f}, {-86.92f, 29.39f, 24.74f}
};
GLuint headlightMaps = 0;
gps::Shader headlightShader;

GLuint shadowMapFBO; // buffer de shadow maps
GLuint depthMapTexture; // textura pentru shadow maps
const float cascadeEnd[CASCADE_COUNT] = {CASCADE_NEAR_END, CASCADE_MIDDLE_END, CASCADE_FAR_END, FAR_PLANE};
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
    return ground.LoadModel(OBJECTS_PATH "project/Terrain/Teren_UFO.obj") &&
           mountain.LoadModel(OBJECTS_PATH "project/Munte/Teren_UFO.obj") &&
           rocks.LoadModel(OBJECTS_PATH "project/Rocks/Teren_UFO.obj") &&
           cow.LoadModel(OBJECTS_PATH "project/Cow/Teren_UFO.obj") &&
           ufo.LoadModel(OBJECTS_PATH "project/UFO/Teren_UFO.obj") &&
           van1.LoadModel(OBJECTS_PATH "project/Van1/Teren_UFO.obj") &&
           van2.LoadModel(OBJECTS_PATH "project/Van2/Teren_UFO.obj") &&
           tablet.LoadModel(OBJECTS_PATH "project/Tablet/Teren_UFO.obj") &&
           trees.LoadModel(OBJECTS_PATH "project/Trees/Teren_UFO.obj") &&
           grass.LoadModel(OBJECTS_PATH "project/Grass/Teren_UFO.obj");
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

    if (key == GLFW_KEY_B && action == GLFW_PRESS) {
        if (liftTime < 0.0f || liftTime >= LIFT_END + BEAM_FADE_SECONDS)
            liftTime = 0.0f;
    }

    if (key == GLFW_KEY_G && action == GLFW_PRESS)
        fogEnabled = !fogEnabled;
    if (key == GLFW_KEY_F && action == GLFW_PRESS)
        flashlight = !flashlight;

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
			cameraSpeed = SPRINT_MULTIPLIER * INITIAL_CAMERA_SPEED;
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

	camera.rotate(xoffset,yoffset);

}

void scrollCallback(GLFWwindow* window, double xoffset, double yoffset) {
    fov = glm::clamp(fov - (float)yoffset, MIN_FOV, MAX_FOV);
    updateProjection();
}

void processMovement()
{
	if (pressedKeys[GLFW_KEY_J]) {
		lightAngle -= LIGHT_ROTATION_STEP;
	}

	if (pressedKeys[GLFW_KEY_L]) {
		lightAngle += LIGHT_ROTATION_STEP;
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

	glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, OPENGL_MAJOR_VERSION);
	glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, OPENGL_MINOR_VERSION);
	glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GL_TRUE);
	glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);


    //window scaling for HiDPI displays
    glfwWindowHint(GLFW_SCALE_TO_MONITOR, GLFW_TRUE);

    //for sRBG framebuffer
    glfwWindowHint(GLFW_SRGB_CAPABLE, GLFW_TRUE);

    //for antialising
    glfwWindowHint(GLFW_SAMPLES, MSAA_SAMPLES);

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

	glfwSwapInterval(VSYNC_INTERVAL);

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
	glClearColor(BACKGROUND_GRAY, BACKGROUND_GRAY, BACKGROUND_GRAY, 1.0f);
	glViewport(0, 0, retina_width, retina_height);

	glEnable(GL_DEPTH_TEST); // enable depth-testing
	glDepthFunc(GL_LESS); // depth-testing interprets a smaller value as "closer"
	glEnable(GL_CULL_FACE); // cull face
	glCullFace(GL_BACK); // cull back face
	glFrontFace(GL_CCW); // GL_CCW for counter clock-wise

	glEnable(GL_FRAMEBUFFER_SRGB);
}

void initShaders() {
    beamShader.loadShader(SHADERS_PATH "beam.vert", SHADERS_PATH "beam.frag");
    fireflyShader.loadShader(SHADERS_PATH "fireflies.vert", SHADERS_PATH "fireflies.frag");
    glGenVertexArrays(1, &emptyVAO);
    sceneShader.loadShader(SHADERS_PATH "shaderStart.vert", SHADERS_PATH "shaderStart.frag");
    headlightShader.loadShader(SHADERS_PATH "depthMap.vert", SHADERS_PATH "headlightDepth.frag");
    headlightShader.useShaderProgram();
    headlightShader.setFloat("alphaCutoff", ALPHA_CUTOFF);
    headlightShader.setInt("diffuseTexture", DIFFUSE_TEXTURE_UNIT);
    headlightShader.setFloat("farPlane", HEADLIGHT_FAR * SCENE_SCALE);

    shadowShader.loadShader(SHADERS_PATH "depthMap.vert", SHADERS_PATH "depthMap.frag");

    shadowShader.useShaderProgram();
    shadowShader.setFloat("alphaCutoff", ALPHA_CUTOFF);
    shadowShader.setInt("diffuseTexture", DIFFUSE_TEXTURE_UNIT);

    sceneShader.useShaderProgram();
    sceneShader.setFloat("alphaCutoff", ALPHA_CUTOFF);
    sceneShader.setFloat("cascadeBlendStart", CASCADE_BLEND_START);
    sceneShader.setInt("diffuseTexture", DIFFUSE_TEXTURE_UNIT);
    sceneShader.setInt("specularTexture", SPECULAR_TEXTURE_UNIT);
    sceneShader.setInt("emissionTexture", EMISSION_TEXTURE_UNIT);
    sceneShader.setInt("shadowMap", SHADOW_TEXTURE_UNIT);
    sceneShader.setInt("headlightMaps", HEADLIGHT_TEXTURE_UNIT);
    sceneShader.setFloat("headlightFar", HEADLIGHT_FAR);
    for (int i = 0; i < HEADLIGHT_COUNT; i++) {
        std::string name = "headlights[" + std::to_string(i) + "]";
        sceneShader.setVec3(name.c_str(), headlights[i]);
    }
    sceneShader.setFloatArray("cascadeEnd[0]", cascadeEnd, CASCADE_COUNT);
}

bool initFBO() {
    // Each layer stores the depth map for one camera range.
    glGenTextures(1, &depthMapTexture);
    glBindTexture(GL_TEXTURE_2D_ARRAY, depthMapTexture);
    glTexImage3D(GL_TEXTURE_2D_ARRAY, 0, GL_DEPTH_COMPONENT, SHADOW_MAP_SIZE, SHADOW_MAP_SIZE,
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
        start = cascadeEnd[i - 1] * CASCADE_BLEND_START;
    float end = cascadeEnd[i];
    float middle = (start + end) / 2.0f;

    // Sfera cuprinde cascada si isi pastreaza raza la rotirea camerei.
    float halfWidth = end / projection[0][0];
    float halfHeight = end / projection[1][1];
    float radius = glm::length(glm::vec3(halfWidth, halfHeight, end - middle));

    glm::vec4 center = cameraToLight * glm::vec4(0, 0, -middle, 1);
    float texel = 2.0f * radius / SHADOW_MAP_SIZE;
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

// Aceleasi transformari pentru imagine si pentru fiecare cascada de umbre.
void updateAbduction() {
    if (liftTime >= 0.0f)
        liftTime += deltaTime;

    float lift = glm::smoothstep(BEAM_FADE_SECONDS, LIFT_END, liftTime);
    beamStrength = glm::smoothstep(0.0f, BEAM_FADE_SECONDS, liftTime)
                 - glm::smoothstep(LIFT_END, LIFT_END + BEAM_FADE_SECONDS, liftTime);

    shipPosition = COW_CENTER;
    shipPosition.y += HOVER_HEIGHT + HOVER_AMPLITUDE * glm::sin(lastFrame * HOVER_SPEED);

    // Mutam centrul OZN-ului la origine, il indreptam si il rotim deasupra vacii.
    glm::mat4 scene = glm::scale(glm::mat4(1.0f), glm::vec3(SCENE_SCALE));
    flyingShipModel = glm::translate(scene, shipPosition);
    flyingShipModel = glm::rotate(flyingShipModel, lastFrame * SHIP_SPIN_SPEED, glm::vec3(0, 1, 0));
    flyingShipModel = glm::rotate(flyingShipModel, glm::radians(SHIP_LEVEL_DEGREES), glm::vec3(0, 0, 1));
    flyingShipModel = glm::translate(flyingShipModel, -SHIP_CENTER);

    glm::vec3 position = glm::mix(COW_CENTER, shipPosition, lift);
    cowModel = glm::translate(scene, position);
    cowModel = glm::rotate(cowModel, glm::radians(COW_TILT_DEGREES) * lift, glm::vec3(0, 0, 1));
    cowModel = glm::translate(cowModel, -COW_CENTER);
}

void drawObjects(gps::Shader& shader, bool depthPass) {
    glm::mat4 model = glm::scale(glm::mat4(1.0f), glm::vec3(SCENE_SCALE));
    drawObject(ground, shader, model, depthPass);
    drawObject(mountain, shader, model, depthPass);
    drawObject(rocks, shader, model, depthPass);
    if (liftTime < LIFT_END)
        drawObject(cow, shader, cowModel, depthPass);
    if (!depthPass) shader.setBool("isUfo", true);
    drawObject(ufo, shader, model, depthPass);
    drawObject(ufo, shader, flyingShipModel, depthPass);
    if (!depthPass) shader.setBool("isUfo", false);
    drawObject(van1, shader, model, depthPass);
    drawObject(van2, shader, model, depthPass);
    drawObject(tablet, shader, model, depthPass);
    // Frunzele sunt plane si trebuie vazute din ambele parti.
    glDisable(GL_CULL_FACE);
    drawObject(trees, shader, model, depthPass);
    glEnable(GL_CULL_FACE);
    drawObject(grass, shader, model, depthPass);
}

// Farurile si obiectele din raza lor sunt fixe.
bool initHeadlightShadows() {
    // Ordinea fetelor OpenGL: +X, -X, +Y, -Y, +Z, -Z.
    const glm::vec3 directions[] = {
        {1,0,0}, {-1,0,0}, {0,1,0}, {0,-1,0}, {0,0,1}, {0,0,-1}
    };
    const glm::vec3 up[] = {
        {0,-1,0}, {0,-1,0}, {0,0,1}, {0,0,-1}, {0,-1,0}, {0,-1,0}
    };

    glGenTextures(1, &headlightMaps);
    glActiveTexture(GL_TEXTURE0 + HEADLIGHT_TEXTURE_UNIT);
    glBindTexture(GL_TEXTURE_CUBE_MAP_ARRAY, headlightMaps);
    glTexImage3D(GL_TEXTURE_CUBE_MAP_ARRAY, 0, GL_DEPTH_COMPONENT24,
                 HEADLIGHT_MAP_SIZE, HEADLIGHT_MAP_SIZE, HEADLIGHT_COUNT * CUBEMAP_FACE_COUNT,
                 0, GL_DEPTH_COMPONENT, GL_FLOAT, nullptr);
    glTexParameteri(GL_TEXTURE_CUBE_MAP_ARRAY, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_CUBE_MAP_ARRAY, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_CUBE_MAP_ARRAY, GL_TEXTURE_COMPARE_MODE, GL_COMPARE_REF_TO_TEXTURE);
    glEnable(GL_TEXTURE_CUBE_MAP_SEAMLESS);

    glm::mat4 projection = glm::perspective(glm::radians(CUBE_FACE_FOV), 1.0f,
                                            HEADLIGHT_NEAR * SCENE_SCALE, HEADLIGHT_FAR * SCENE_SCALE);
    headlightShader.useShaderProgram();
    glViewport(0, 0, HEADLIGHT_MAP_SIZE, HEADLIGHT_MAP_SIZE);
    glBindFramebuffer(GL_FRAMEBUFFER, shadowMapFBO);
    for (int i = 0; i < HEADLIGHT_COUNT; i++) {
        glm::vec3 position = headlights[i] * SCENE_SCALE;
        headlightShader.setVec3("lightPosition", position);
        for (int face = 0; face < CUBEMAP_FACE_COUNT; face++) {
            int layer = i * CUBEMAP_FACE_COUNT + face;
            glFramebufferTextureLayer(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, headlightMaps, 0, layer);
            if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) {
                glBindFramebuffer(GL_FRAMEBUFFER, 0);
                return false;
            }
            glClear(GL_DEPTH_BUFFER_BIT);
            glm::mat4 lightView = glm::lookAt(position, position + directions[face], up[face]);
            headlightShader.setMat4("lightSpaceTrMatrix", projection * lightView);
            drawObjects(headlightShader, true);
        }
    }
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    return true;
}

void renderShadowPass(const glm::vec3& direction) {
    glm::mat4 lightView = glm::lookAt(glm::vec3(0), -direction, glm::vec3(0, 1, 0));
    glm::mat4 cameraToLight = lightView * glm::inverse(view);

    glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
    shadowShader.useShaderProgram();
    glViewport(0, 0, SHADOW_MAP_SIZE, SHADOW_MAP_SIZE);
    glBindFramebuffer(GL_FRAMEBUFFER, shadowMapFBO);
    // Pastreaza si obiectele dinspre lumina care arunca umbre in cascada.
    glEnable(GL_DEPTH_CLAMP);
    for (int i = 0; i < CASCADE_COUNT; i++) {
        updateCascade(i, lightView, cameraToLight);
        glFramebufferTextureLayer(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, depthMapTexture, 0, i);
        glClear(GL_DEPTH_BUFFER_BIT);
        shadowShader.setMat4("lightSpaceTrMatrix", lightMatrices[i]);
        drawObjects(shadowShader, true);
    }
    glDisable(GL_DEPTH_CLAMP);
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
}

void renderMainPass(const glm::vec3& direction, const glm::vec3& fogColor) {
    glViewport(0, 0, retina_width, retina_height);
    glPolygonMode(GL_FRONT_AND_BACK, renderMode == RenderMode::Wireframe ? GL_LINE : GL_FILL);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    sceneShader.useShaderProgram();
    // Fade direct light near the horizon before switching the shadow direction.
    float strength = glm::smoothstep(0.0f, FULL_LIGHT_HEIGHT, direction.y);
    float daylight = glm::smoothstep(0.0f, DAY_COLOR_HEIGHT, direction.y);
    glm::vec3 lightColor = glm::mix(SUNSET_LIGHT_COLOR, SUNLIGHT_COLOR, daylight);
    if (nightFactor > HORIZON_NIGHT_FACTOR)
        lightColor = MOONLIGHT_COLOR;

    glm::vec3 ambient = glm::mix(DAY_AMBIENT_COLOR, NIGHT_AMBIENT_COLOR, nightFactor);
    sceneShader.setBool("flatShading", renderMode == RenderMode::Flat);
    sceneShader.setBool("fogEnabled", fogEnabled);
    sceneShader.setVec3("fogColor", fogColor);
    sceneShader.setBool("flashlight", flashlight);
    sceneShader.setFloat("vanLights", glm::smoothstep(NIGHT_LIGHTS_START, NIGHT_LIGHTS_FULL, nightFactor));
    sceneShader.setFloat("sceneScale", SCENE_SCALE);
    sceneShader.setFloat("time", lastFrame);
    glm::vec3 light = shipPosition - glm::vec3(0, LIGHT_OFFSET, 0);
    sceneShader.setVec3("shipLight", glm::vec3(view * glm::vec4(light * SCENE_SCALE, 1.0f)));
    sceneShader.setFloat("beamStrength", beamStrength);
    sceneShader.setVec3("ambientColor", ambient);
    sceneShader.setVec3("lightColor", lightColor * strength);
    sceneShader.setMat4("view", view);
    sceneShader.setVec3("lightDir", glm::mat3(view) * direction);
    sceneShader.setMat4Array("lightMatrices[0]", lightMatrices, CASCADE_COUNT);
    sceneShader.setFloatArray("depthPerTexel[0]", depthPerTexel, CASCADE_COUNT);
    sceneShader.setBool("showCascades", showCascades);

    glActiveTexture(GL_TEXTURE0 + SHADOW_TEXTURE_UNIT);
    glBindTexture(GL_TEXTURE_2D_ARRAY, depthMapTexture);
    glActiveTexture(GL_TEXTURE0 + HEADLIGHT_TEXTURE_UNIT);
    glBindTexture(GL_TEXTURE_CUBE_MAP_ARRAY, headlightMaps);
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
    float elevation = glm::radians(SUN_ELEVATION_DEGREES - SUN_TRAVEL_DEGREES * nightFactor);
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
    beamShader.setFloat("bottom", COW_CENTER.y - BEAM_BASE_OFFSET);
    beamShader.setFloat("sceneScale", SCENE_SCALE);
    beamShader.setFloat("strength", beamStrength);
    beamShader.setInt("segments", BEAM_SEGMENTS);

    glEnable(GL_BLEND);
    glBlendFunc(GL_ONE, GL_ONE);
    glDepthMask(GL_FALSE);
    glDisable(GL_CULL_FACE);
    glBindVertexArray(emptyVAO);
    // Doua varfuri pe segment, plus prima pereche pentru inchiderea cercului.
    glDrawArrays(GL_TRIANGLE_STRIP, 0, 2 * (BEAM_SEGMENTS + 1));
    glBindVertexArray(0);
    glEnable(GL_CULL_FACE);
    glDepthMask(GL_TRUE);
    glDisable(GL_BLEND);
}

void drawFireflies() {
    if (nightFactor <= NIGHT_LIGHTS_START) return;

    fireflyShader.useShaderProgram();
    fireflyShader.setMat4("view", view);
    fireflyShader.setMat4("projection", projection);
    fireflyShader.setFloat("time", lastFrame);
    fireflyShader.setFloat("sceneScale", SCENE_SCALE);
    fireflyShader.setFloat("brightness", glm::smoothstep(NIGHT_LIGHTS_START, NIGHT_LIGHTS_FULL, nightFactor));

    // Puncte luminoase care se aduna peste imagine, fara sa scrie in depth buffer.
    glEnable(GL_PROGRAM_POINT_SIZE);
    glEnable(GL_BLEND);
    glBlendFunc(GL_ONE, GL_ONE);
    glDepthMask(GL_FALSE);
    glBindVertexArray(emptyVAO);
    glDrawArrays(GL_POINTS, 0, FIREFLY_COUNT);
    glBindVertexArray(0);
    glDepthMask(GL_TRUE);
    glDisable(GL_BLEND);
    glDisable(GL_PROGRAM_POINT_SIZE);
}

void renderScene() {
    view = camera.getViewMatrix();
    updateDayNight();
    updateAbduction();
    glm::vec3 sun = getSunDirection();
    glm::vec3 direction = sun;
    if (sun.y < 0.0f)
        direction = -sun;

    renderShadowPass(direction);
    glm::vec3 fogColor = glm::mix(DAY_FOG_COLOR, NIGHT_FOG_COLOR, nightFactor);
    renderMainPass(direction, fogColor);
    skybox.draw(view, projection, sun, nightFactor, fogEnabled, fogColor);
    drawBeam();
    drawFireflies();
    if (!showCascades && renderMode != RenderMode::Wireframe) {
        float bloomFactor = glm::smoothstep(BLOOM_START, BLOOM_FULL, nightFactor);
        bloom.draw(retina_width, retina_height, BLOOM_INTENSITY * bloomFactor);
    }
}

void cleanup() {
    ground.cleanup();
    mountain.cleanup();
    rocks.cleanup();
    cow.cleanup();
    ufo.cleanup();
    van1.cleanup();
    van2.cleanup();
    tablet.cleanup();
    trees.cleanup();
    grass.cleanup();
    glUseProgram(0);
    bloom.cleanup();
    skybox.cleanup();
    glDeleteVertexArrays(1, &emptyVAO);
    beamShader.cleanup();
    fireflyShader.cleanup();
    sceneShader.cleanup();
    shadowShader.cleanup();
    headlightShader.cleanup();
    glDeleteTextures(1, &headlightMaps);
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
    updateAbduction();
    if (!initFBO() || !initHeadlightShadows()) {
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
