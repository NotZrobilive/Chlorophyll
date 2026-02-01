#include "Camera.h"

Camera::Camera(int width, int height) : screenWidth(width), screenHeight(height) {
    position = glm::vec2(0.0f, 0.0f);
}

Camera::~Camera() {}

void Camera::update() {
    // Placeholder for future cool stuff like Screen Shake!
}

void Camera::setPosition(glm::vec2 newPos) {
    position = newPos;
}

glm::mat4 Camera::getViewMatrix() {
    // 1. Start with an identity matrix
    glm::mat4 view = glm::mat4(1.0f);

    // 2. Center the camera
    // We want the player (position) to be in the MIDDLE of the screen.
    // So we offset the world by half the screen size.
    glm::vec2 centerOffset = glm::vec2(screenWidth / 2.0f, screenHeight / 2.0f);

    // 3. Translate the world
    // Formula: (ScreenCenter - PlayerPosition)
    view = glm::translate(view, glm::vec3(centerOffset - position, 0.0f));

    return view;
}