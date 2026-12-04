#ifndef Camera_hpp
#define Camera_hpp

#define GLM_ENABLE_EXPERIMENTAL

#include <glm/glm.hpp>
#include <glm/gtx/transform.hpp>

namespace gps {
    
    enum MOVE_DIRECTION {MOVE_FORWARD, MOVE_BACKWARD, MOVE_RIGHT, MOVE_LEFT, MOVE_UP, MOVE_DOWN};
    
    class Camera {

    public:

        float fov;
        float nearPlane;
        float farPlane;
        float speed;
        //Camera constructor
        Camera(glm::vec3 cameraPosition, glm::vec3 cameraTarget, glm::vec3 cameraUp);
        //return the view matrix, using the glm::lookAt() function
        glm::mat4 getViewMatrix();
        //update the camera internal parameters following a camera move event
        void move(MOVE_DIRECTION direction);
        //update the camera internal parameters following a camera rotate event
        //yaw - camera rotation around the y axis
        //pitch - camera rotation around the x axis
        void rotate(float xoffset, float yoffset);
        void update(float deltaTime);

        //Getters:
        glm::mat4 getProjectionMatrix(float aspectRatio) {
            return glm::perspective(glm::radians(fov), aspectRatio, nearPlane, farPlane);
        }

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
        float inertia = 8.0f;
    };    
}

#endif /* Camera_hpp */
