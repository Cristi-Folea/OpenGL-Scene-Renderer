#ifndef Camera_hpp
#define Camera_hpp

#define GLM_ENABLE_EXPERIMENTAL

#include <glm/glm.hpp>
#include <glm/gtx/transform.hpp>

// Camera: unghiuri in grade, distante in unitatile scenei
#define CAMERA_START_POSITION glm::vec3(-30, 116, 178)
#define CAMERA_START_TARGET glm::vec3(-26, 19, 40)
#define INITIAL_CAMERA_SPEED 100.0f
#define SPRINT_MULTIPLIER 2.0f
#define CAMERA_INERTIA 8.0f
#define MOUSE_SENSITIVITY 0.05f
#define MAX_PITCH_DEGREES 89.0f
#define INITIAL_FOV 65.0f
#define MIN_FOV 1.0f
#define MAX_FOV 90.0f
#define NEAR_PLANE 0.1f
#define FAR_PLANE 1000.0f

namespace gps {
    
    enum MOVE_DIRECTION {MOVE_FORWARD, MOVE_BACKWARD, MOVE_RIGHT, MOVE_LEFT, MOVE_UP, MOVE_DOWN};
    
    class Camera {

    public:
        //Camera constructor
        Camera(glm::vec3 cameraPosition, glm::vec3 cameraTarget, glm::vec3 cameraUp);
        //return the view matrix, using the glm::lookAt() function
        glm::mat4 getViewMatrix();
        //update the camera internal parameters following a camera move event
        void move(MOVE_DIRECTION direction, float speed);
        //update the camera internal parameters following a camera rotate event
        //yaw - camera rotation around the y axis
        //pitch - camera rotation around the x axis
        void rotate(float xoffset, float yoffset);

        void update(float deltaTime);
        
    private:

        float yaw = 0.0f;
        float pitch = 0.0f;

        glm::vec3 cameraPosition;
        glm::vec3 cameraTarget;
        glm::vec3 cameraFrontDirection;
        glm::vec3 cameraRightDirection;
        glm::vec3 cameraUpDirection;

        glm::vec3 velocity{0.0f};
        glm::vec3 movementInput{0.0f};
        float targetSpeed = 0.0f;
        float inertia = CAMERA_INERTIA;
    };    
}

#endif /* Camera_hpp */
