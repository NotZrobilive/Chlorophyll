#pragma once
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

class Camera {
public:
    // We need width/height to center the camera on the player
    Camera(int width, int height);
    ~Camera();

    void update();
    void setPosition(glm::vec2 newPos);
    glm::vec2 getPosition() { return position; }

    // This is the magic function that gives us the matrix for the shader
    glm::mat4 getViewMatrix();

private:
    glm::vec2 position;
    int screenWidth;
    int screenHeight;
};