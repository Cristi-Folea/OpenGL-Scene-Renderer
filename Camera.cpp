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
    // void Camera::move(MOVE_DIRECTION direction, float speed) {
    //     //TODO
    //     // Nu face ca in minecraft unde daca apesi space se duce in sus, regardless de front direction
    //     // vai ce faaain
    //     auto newFrontDirection = glm::normalize(cameraTarget - cameraPosition);
    //     auto newRightDirection = glm::normalize(glm::cross(newFrontDirection, cameraUpDirection));
    //     auto newUpDirection = glm::normalize(glm::cross(newRightDirection, newFrontDirection));
    //
    //     auto deplasareFront = newFrontDirection * speed;
    //     auto deplasareRight = newRightDirection * speed;
    //     auto deplasareUp = newUpDirection * speed;
    //
    //     switch (direction) {
    //         case MOVE_FORWARD:
    //             cameraPosition = cameraPosition + deplasareFront;
    //             cameraTarget = cameraTarget + deplasareFront;
    //             break;
    //         case MOVE_BACKWARD:
    //             cameraPosition = cameraPosition - deplasareFront;
    //             cameraTarget = cameraTarget - deplasareFront;
    //             break;
    //         case MOVE_RIGHT:
    //             cameraPosition = cameraPosition + deplasareRight;
    //             cameraTarget = cameraTarget + deplasareRight;
    //             break;
    //         case MOVE_LEFT:
    //             cameraPosition = cameraPosition - deplasareRight;
    //             cameraTarget = cameraTarget - deplasareRight;
    //             break;
    //         case MOVE_UP:
    //             cameraPosition = cameraPosition + deplasareUp;
    //             cameraTarget = cameraTarget + deplasareUp;
    //             break;
    //         case MOVE_DOWN:
    //             cameraPosition = cameraPosition - deplasareUp;
    //             cameraTarget = cameraTarget - deplasareUp;
    //             break;
    //     }


    void Camera::move(MOVE_DIRECTION direction, float speed) {

        glm::vec3 front = glm::normalize(cameraTarget - cameraPosition);
        glm::vec3 right = glm::normalize(glm::cross(front, cameraUpDirection));
        // glm::vec3 up    = glm::normalize(glm::cross(right, front));
        glm::vec3 up = glm::vec3(0.0f, 1.0f, 0.0f);

        switch (direction) {
            case MOVE_FORWARD:  movementInput +=  front; break;
            case MOVE_BACKWARD: movementInput += -front; break;
            case MOVE_RIGHT:    movementInput +=  right; break;
            case MOVE_LEFT:     movementInput += -right; break;
            case MOVE_UP:       movementInput +=  up;    break;
            case MOVE_DOWN:     movementInput += -up;    break;
        }
        targetSpeed = speed;

    }

    void Camera::update(float deltaTime) {
        glm::vec3 target(0.0f);
        if (glm::length(movementInput) > 0.0f)
            target = glm::normalize(movementInput) * targetSpeed;

        float t = 1.0f - glm::exp(-inertia * deltaTime);
        velocity = velocity + (target - velocity) * t;

        glm::vec3 delta = velocity * deltaTime;
        cameraPosition += delta;
        cameraTarget   += delta;

        movementInput = glm::vec3(0.0f);
        targetSpeed = 0.0f;
    }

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
