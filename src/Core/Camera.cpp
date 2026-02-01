#include "Camera.h"
#include <glm/gtc/matrix_transform.hpp> // Essential for ortho/translate

Camera::Camera(int width, int height) 
    : screenWidth(width), screenHeight(height), zoom(1.0f) {
    position = glm::vec2(0.0f, 0.0f);
}

Camera::~Camera() {}

void Camera::update() {
    // Pro-tip: If you add Screen Shake later, apply a random offset here
    // to the 'position' only during the getViewMatrix call.
}

glm::mat4 Camera::getViewMatrix() {
    glm::mat4 view = glm::mat4(1.0f);

    // 1. We move the "eye" to the center of the screen
    glm::vec2 center = glm::vec2(screenWidth * 0.5f, screenHeight * 0.5f);

    // 2. The Order Matters: Translate to center -> Scale (Zoom) -> Translate to position
    view = glm::translate(view, glm::vec3(center, 0.0f));
    view = glm::scale(view, glm::vec3(zoom, zoom, 1.0f)); 
    view = glm::translate(view, glm::vec3(-position, 0.0f));

    return view;
}

// YOU NEED THIS: This tells OpenGL how to handle your screen space.
glm::mat4 Camera::getProjectionMatrix() {
    // Top-left is 0,0; Bottom-right is Width, Height
    return glm::ortho(0.0f, (float)screenWidth, (float)screenHeight, 0.0f, -1.0f, 1.0f);
}
