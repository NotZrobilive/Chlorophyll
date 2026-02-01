#pragma once
#include <SDL2/SDL.h>
#define GL_GLEXT_PROTOTYPES
#include <SDL2/SDL_opengl.h>
#include <iostream>
#include <glm/glm.hpp>
#include <vector>
#include <string>

#include "Core/Camera.h"
#include "Shader.h"
#include "World/GameObject.h"
#include "World/SpriteData.h"

class Game {
public:
    Game();
    ~Game();

    void init(const char* title, int xpos, int ypos, int width, int height, bool fullscreen);
    void handleEvents();
    void update();
    void render();
    void clean();
    bool running() { return isRunning; }

    // --- RESOURCE LOADING ---
    void loadLevel(const char* levelPath);
    bool loadSpriteData(const char* dataPath);

private:
    bool isRunning;
    SDL_Window* window;
    SDL_GLContext context;

    // --- SYSTEMS ---
    Shader* shader;
    Camera* camera;

    GameObject* player;
    SpriteData* spriteResources;

    // --- GL OBJECTS ---
    GLuint VAO;
    GLuint VBO;

    // --- PLAYER STATE ---
    glm::vec2 playerPos;
    glm::vec2 playerVelocity;
    bool isGrounded;
    int playerDirection = 1; // 1 = Right, -1 = Left

    // --- PHYSICS CONSTANTS ---
    float moveSpeed;
    float jumpForce;
    float gravity;

    // --- ABILITIES: DASH (Added these!) ---
    bool isDashing = false;
    bool canDash = true;
    float dashTimer = 0.0f;
    float dashDuration = 0.15f;
    float dashSpeed = 1000.0f;
    float dashCooldown = 0.0f;
    float dashCooldownMax = 0.4f;

    // --- DELTA TIME ---
    Uint64 lastTime;
    float deltaTime;

    // --- ANIMATION STATE ---
    int currentFrameIndex;
    float frameTimer;
    float frameDuration;

    std::vector<std::string> idleFrames;
    std::vector<std::string> runFrames;
    std::vector<std::string> dashFrames;
    const std::vector<std::string>* currentFrames;

    // --- TILEMAP SYSTEM ---
    std::vector<int> levelMap;
    int mapWidth;
    int mapHeight;
    int tileSize;
};
