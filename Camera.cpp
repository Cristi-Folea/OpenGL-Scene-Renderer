#include "Camera.hpp"

namespace gps {

    //Camera constructor
    Camera::Camera(glm::vec3 cameraPosition, glm::vec3 cameraTarget, glm::vec3 cameraUp) {
        //TODO
        this->cameraPosition = cameraPosition;
        this->cameraTarget = cameraTarget;
        this->cameraUpDirection = cameraUp;

        auto direction = glm::normalize(cameraTarget - cameraPosition);
        yaw = glm::degrees(atan2(direction.z, direction.x));
        pitch = glm::degrees(asin(direction.y));
        
    }

    //return the view matrix, using the glm::lookAt() function
    glm::mat4 Camera::getViewMatrix() {
        return glm::lookAt(cameraPosition, cameraTarget, this->cameraUpDirection);
    }

    //update the camera internal parameters following a camera move event
    void Camera::move(MOVE_DIRECTION direction, float speed) {
        //TODO
        // Nu face ca in minecraft unde daca apesi space se duce in sus, regardless de front direction
        // vai ce faaain
        auto newFrontDirection = glm::normalize(cameraTarget - cameraPosition);
        auto newRightDirection = glm::normalize(glm::cross(newFrontDirection, cameraUpDirection));
        auto newUpDirection = glm::normalize(glm::cross(newRightDirection, newFrontDirection));

        auto deplasareFront = newFrontDirection * speed;
        auto deplasareRight = newRightDirection * speed;
        auto deplasareUp = newUpDirection * speed;

        switch (direction) {
            case MOVE_FORWARD:
                cameraPosition = cameraPosition + deplasareFront;
                cameraTarget = cameraTarget + deplasareFront;
                break;
            case MOVE_BACKWARD:
                cameraPosition = cameraPosition - deplasareFront;
                cameraTarget = cameraTarget - deplasareFront;
                break;
            case MOVE_RIGHT:
                cameraPosition = cameraPosition + deplasareRight;
                cameraTarget = cameraTarget + deplasareRight;
                break;
            case MOVE_LEFT:
                cameraPosition = cameraPosition - deplasareRight;
                cameraTarget = cameraTarget - deplasareRight;
                break;
            case MOVE_UP:
                cameraPosition = cameraPosition + deplasareUp;
                cameraTarget = cameraTarget + deplasareUp;
                break;
            case MOVE_DOWN:
                cameraPosition = cameraPosition - deplasareUp;
                cameraTarget = cameraTarget - deplasareUp;
                break;
        }

    }

    //update the camera internal parameters following a camera rotate event
    //yaw - camera rotation around the y axis
    //pitch - camera rotation around the x axis
    void Camera::rotate(float xoffset, float yoffset) {

        yaw += xoffset;
        pitch += yoffset;

        if (pitch > 89.0f) {
            pitch = 89.0f;
        }
        if (pitch < -89.0f) {
            pitch = -89.0f;
        }

        glm::vec3 direction;
        direction.x = cos(glm::radians(yaw)) * cos(glm::radians(pitch));
        direction.y = sin(glm::radians(pitch));
        direction.z = sin(glm::radians(yaw)) * cos(glm::radians(pitch));
        cameraTarget = glm::normalize(direction) + cameraPosition;

    }
}
