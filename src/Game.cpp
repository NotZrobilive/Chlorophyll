#include "Game.h"
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include "../vendor/stb_image/stb_image.h"
#include "World/GameObject.h"
#include "Physics/Collision.h"
#include "World/SpriteData.h"
#include "../vendor/json.hpp"
#include <fstream>
#include <string>
#include <iostream>
#include <vector>
#include <algorithm>
#include <cstdlib>

using json = nlohmann::json;

// --- SMART PATH RESOLVER ---
std::string GetAssetPath(const std::string& subPath) {
    std::ifstream f(subPath);
    if (f.good()) return subPath;
    std::string parentPath = "../" + subPath;
    std::ifstream f2(parentPath);
    if (f2.good()) return parentPath;
    return subPath;
}

// --- JSON LEVEL LOADING ---
void Game::loadLevel(const char* rawPath) {
    std::string levelPath = GetAssetPath(rawPath);
    levelMap.clear();

    std::ifstream i(levelPath);
    if (!i.is_open()) {
        std::cout << "[CRITICAL ERROR] Could not open level file!" << std::endl;
        return;
    }

    json j;
    try {
        i >> j;
    } catch (const json::parse_error& e) {
        std::cout << "[ERROR] JSON Parse Error: " << e.what() << std::endl;
        return;
    }

    auto& level = j["levels"][0];

    for (auto& layer : level["layerInstances"]) {
        std::string type = layer["__type"];
        std::string name = layer["__identifier"];

        // 1. LOAD MAP
        if (type == "IntGrid" && name == "Collisions") {
            this->mapWidth = layer["__cWid"];
            this->mapHeight = layer["__cHei"];
            this->tileSize = layer["__gridSize"];
            this->levelMap = layer["intGridCsv"].get<std::vector<int>>();
            std::cout << "[SYSTEM] Map Loaded: " << mapWidth << "x" << mapHeight << std::endl;
        }

        // 2. LOAD PLAYER
        if (type == "Entities" && name == "Player") {
            for (auto& entity : layer["entityInstances"]) {
                if (entity["__identifier"] == "PlayerStart") {
                    float x = entity["__worldX"];
                    float ldtkY = entity["__worldY"]; // Pixels from TOP

                    // [FIX] INVERT Y FOR OPENGL
                    // OpenGL Y = TotalHeight - LDtkY
                    float totalMapHeight = mapHeight * tileSize;
                    float glY = totalMapHeight - ldtkY;

                    if (this->player) {
                        // Center correction (+ half size)
                        this->player->position = glm::vec2(x + (player->size.x/2), glY - (player->size.y/2));
                    }
                    std::cout << "[SYSTEM] Player Spawned at: " << x << ", " << glY << " (Inverted)" << std::endl;
                }
            }
        }
    }
}

// --- SPRITE DATA LOADING ---
bool Game::loadSpriteData(const char* rawPath) {
    std::string dataPath = GetAssetPath(rawPath);
    SDL_RWops* rw = SDL_RWFromFile(dataPath.c_str(), "rb");
    if (rw == NULL) return false;

    Sint64 size = SDL_RWsize(rw);
    std::vector<char> buffer(size);
    SDL_RWread(rw, buffer.data(), 1, size);
    SDL_RWclose(rw);

    try {
        auto data = json::parse(buffer.begin(), buffer.end());
        this->spriteResources->sheetWidth = data["meta"]["size"]["w"].get<int>();
        this->spriteResources->sheetHeight = data["meta"]["size"]["h"].get<int>();

        for (const auto& frame : data["frames"]) {
            std::string name = frame["filename"].get<std::string>();
            int x = frame["frame"]["x"].get<int>();
            int y = frame["frame"]["y"].get<int>();
            int w = frame["frame"]["w"].get<int>();
            int h = frame["frame"]["h"].get<int>();

            Frame newFrame;
            newFrame.offset = glm::vec2( (float)x / this->spriteResources->sheetWidth,
                                         (float)y / this->spriteResources->sheetHeight );
            newFrame.size = glm::vec2( (float)w / this->spriteResources->sheetWidth,
                                       (float)h / this->spriteResources->sheetHeight );
            this->spriteResources->frames[name] = newFrame;
        }
        return true;
    } catch (const json::exception& e) { return false; }
}

Game::Game() {}
Game::~Game() {}

void Game::init(const char* title, int xpos, int ypos, int width, int height, bool fullscreen) {
    int flags = SDL_WINDOW_OPENGL;
    if (fullscreen) flags |= SDL_WINDOW_FULLSCREEN;

    if (SDL_Init(SDL_INIT_VIDEO) == 0) {
        std::cout << "[SYSTEM] Subsystems Initialized..." << std::endl;

        SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 4);
        SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 5);
        SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);

        window = SDL_CreateWindow(title, xpos, ypos, width, height, flags);
        if (!window) return;
        context = SDL_GL_CreateContext(window);
        if (!context) return;

        glClearColor(0.1f, 0.8f, 0.3f, 1.0f);

        // --- SYSTEMS INIT ---
        camera = new Camera(width, height);

        // Smart Path Shaders
        std::string vertPath = GetAssetPath("assets/shaders/default.vert");
        std::string fragPath = GetAssetPath("assets/shaders/default.frag");
        shader = new Shader(vertPath.c_str(), fragPath.c_str());

        // --- SPRITE DATA ---
        this->spriteResources = new SpriteData();
        if (!loadSpriteData("assets/sprites/player_sheet.json")) {
            std::cout << "[CRITICAL] Failed to load sprite data. Aborting." << std::endl;
            isRunning = false;
            return;
        }

        // --- PLAYER INIT ---
        this->player = new GameObject(glm::vec2(0.0f, 0.0f), glm::vec2(40.0f, 87.0f));

        // --- LEVEL LOADING ---
        loadLevel("assets/levels/world.ldtk");

        // --- ANIMATION INIT ---
        idleFrames = {
            "idle00.png", "idle01.png", "idle02.png", "idle03.png",
            "idle04.png", "idle05.png", "idle06.png", "idle07.png",
            "idle08.png", "idle09.png", "idle10.png", "idle11.png"
        };
        runFrames = {
            "run000.png", "run001.png", "run002.png", "run003.png",
            "run004.png", "run005.png", "run006.png", "run007.png"
        };

        // NEW: DASH FRAMES
        dashFrames = {
            "dash000.png", "dash001.png", "dash002.png", "dash003.png", "dash004.png"
        };

        currentFrames = &idleFrames;

        currentFrameIndex = 0;
        frameTimer = 0.0f;
        frameDuration = 0.1f;

        // --- PHYSICS CONSTANTS ---
        playerVelocity = glm::vec2(0.0f, 0.0f);
        moveSpeed = 400.0f;
        jumpForce = 600.0f;
        gravity = 1500.0f;
        isGrounded = false;
        lastTime = SDL_GetPerformanceCounter();

        // Geometry Setup (VAO/VBO)
        float vertices[] = {
            0.5f,  0.5f, 0.0f,   1.0f, 1.0f,
            0.5f, -0.5f, 0.0f,   1.0f, 0.0f,
            -0.5f, -0.5f, 0.0f,   0.0f, 0.0f,

            -0.5f, -0.5f, 0.0f,   0.0f, 0.0f,
            -0.5f,  0.5f, 0.0f,   0.0f, 1.0f,
            0.5f,  0.5f, 0.0f,   1.0f, 1.0f
        };

        glGenVertexArrays(1, &VAO);
        glGenBuffers(1, &VBO);
        glBindVertexArray(VAO);
        glBindBuffer(GL_ARRAY_BUFFER, VBO);
        glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_STATIC_DRAW);
        glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 5 * sizeof(float), (void*)0);
        glEnableVertexAttribArray(0);
        glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 5 * sizeof(float), (void*)(3 * sizeof(float)));
        glEnableVertexAttribArray(1);

        // --- TEXTURE LOADING ---
        unsigned int texture;
        glGenTextures(1, &texture);
        glBindTexture(GL_TEXTURE_2D, texture);

        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        stbi_set_flip_vertically_on_load(true);

        int widthImg, heightImg, nrChannels;

        // Smart Path Texture
        std::string texturePath = GetAssetPath("assets/sprites/player_sheet.png");
        stbi_uc *data = stbi_load(texturePath.c_str(), &widthImg, &heightImg, &nrChannels, 0);

        if (data) {
            GLenum format = (nrChannels == 4) ? GL_RGBA : GL_RGB;
            glTexImage2D(GL_TEXTURE_2D, 0, format, widthImg, heightImg, 0, format, GL_UNSIGNED_BYTE, data);
            glGenerateMipmap(GL_TEXTURE_2D);
            std::cout << "[SYSTEM] Texture Loaded: " << texturePath << std::endl;
        } else {
            std::cout << "[ERROR] Failed to load texture at: " << texturePath << std::endl;
        }
        stbi_image_free(data);

        isRunning = true;
    } else {
        isRunning = false;
    }
}
void Game::handleEvents() {
    SDL_Event event; SDL_PollEvent(&event);
    if (event.type == SDL_QUIT || (event.type == SDL_KEYDOWN && event.key.keysym.sym == SDLK_ESCAPE)) isRunning = false;
    if (event.type == SDL_KEYDOWN && event.key.keysym.sym == SDLK_SPACE && isGrounded) {
        playerVelocity.y = jumpForce; isGrounded = false;
    }
}

// Game.cpp

// Game.cpp

// Game.cpp

void Game::update() {
    // --- 0. DELTA TIME ---
    Uint64 now = SDL_GetPerformanceCounter();
    deltaTime = (float)(now - lastTime) / (float)SDL_GetPerformanceFrequency();
    lastTime = now;
    if (!player) return;

    // --- 1. ABILITY STATE MANAGEMENT ---
    // Cooldown Timer
    if (dashCooldown > 0.0f) {
        dashCooldown -= deltaTime;
    }
    // Reset Dash ability when hitting the ground (Celeste Style)
    if (isGrounded) {
        canDash = true;
    }

    // --- 2. INPUT HANDLING ---
    const Uint8* k = SDL_GetKeyboardState(NULL);

    // DASH TRIGGER (Left Shift)
    // Checks: Key pressed + Has ability + Not already dashing + Cooldown finished
    if (k[SDL_SCANCODE_LSHIFT] && canDash && !isDashing && dashCooldown <= 0.0f) {
        isDashing = true;
        dashTimer = dashDuration;
        canDash = false;            // Consume the dash charge
        dashCooldown = dashCooldownMax;
        playerVelocity.y = 0.0f;    // Defy gravity immediately
        std::cout << "[ACTION] Dash!" << std::endl;
    }

    // MOVEMENT & GRAVITY LOGIC
    if (isDashing) {
        // --- DASH PHYSICS ---
        // Move FAST, ignore Gravity, lock Y axis
        playerVelocity.x = dashSpeed * playerDirection;
        playerVelocity.y = 0.0f;

        dashTimer -= deltaTime;
        if (dashTimer <= 0.0f) {
            isDashing = false;
            // Brake slightly after dash so you don't fly off the map
            playerVelocity.x = moveSpeed * playerDirection;
        }
    }
    else {
        // --- NORMAL PHYSICS ---
        playerVelocity.x = 0.0f;
        if (k[SDL_SCANCODE_A]) { playerVelocity.x = -moveSpeed; playerDirection = -1; }
        if (k[SDL_SCANCODE_D]) { playerVelocity.x = moveSpeed; playerDirection = 1; }

        // Gravity
        playerVelocity.y -= gravity * deltaTime;
    }

    // Reset grounded state (physics will set it to true if we land)
    isGrounded = false;

    // --- 3. ANIMATION CONTROL ---
    const std::vector<std::string>* nextFrames;

    // Priority 1: Dash
    if (isDashing) {
        nextFrames = &dashFrames;
    }
    // Priority 2: Running
    else if (playerVelocity.x != 0.0f) {
        nextFrames = &runFrames;
    }
    // Priority 3: Idle
    else {
        nextFrames = &idleFrames;
    }

    // Swapping Logic
    if (nextFrames != currentFrames) {
        currentFrames = nextFrames;
        currentFrameIndex = 0;
        frameTimer = 0.0f;
    }

    // Frame Advance
    if (!currentFrames->empty()) {
        // Play Dash faster (0.03s) because it only has 5 frames
        // Normal animations play at regular speed (0.1f)
        float currentSpeed = (isDashing) ? 0.03f : 0.1f;

        frameTimer += deltaTime;
        if (frameTimer >= currentSpeed) {
            currentFrameIndex = (currentFrameIndex + 1) % currentFrames->size();
            frameTimer = 0.0f;
        }
    }

    // --- 4. COLLISION LAMBDA (The "Gold Standard") ---
    auto checkCollisions = [&](bool isXAxis) {
        // Grid Optimization: Only check 3x3 area around player
        int pGridRow = floor((mapHeight * tileSize - player->position.y) / tileSize);
        int pGridCol = floor(player->position.x / tileSize);

        int startRow = std::max(0, pGridRow - 2);
        int endRow = std::min(mapHeight, pGridRow + 3);
        int startCol = std::max(0, pGridCol - 2);
        int endCol = std::min(mapWidth, pGridCol + 3);

        for (int row = startRow; row < endRow; row++) {
            for (int col = startCol; col < endCol; col++) {
                if (levelMap[row * mapWidth + col] == 1) { // 1 = Wall

                    // Grid -> World Conversion (Inverted Y)
                    float platX = (col * tileSize) + (tileSize / 2.0f);
                    float platY = ((mapHeight - 1 - row) * tileSize) + (tileSize / 2.0f);
                    GameObject tempPlatform(glm::vec2(platX, platY), glm::vec2(tileSize, tileSize));

                    // HITBOX MODIFIERS
                    GameObject playerHitbox = *player;

                    if (isXAxis) {
                        // "Shin Breaker": Lift feet to ignore floor seams
                        float stepHeight = 4.0f;
                        playerHitbox.size.y -= stepHeight;
                        playerHitbox.position.y += stepHeight / 2.0f;
                    }
                    else {
                        // "Shoulder Tuck": Shrink width to avoid sticking to walls
                        float skinWidth = 4.0f;
                        playerHitbox.size.x -= skinWidth;
                    }

                    if (Collision::CheckAABB(playerHitbox, tempPlatform)) {
                        // RESOLUTION
                        if (isXAxis) {
                            if (playerVelocity.x > 0.0f) player->position.x = tempPlatform.Left() - (player->size.x / 2.0f);
                            else if (playerVelocity.x < 0.0f) player->position.x = tempPlatform.Right() + (player->size.x / 2.0f);
                            playerVelocity.x = 0.0f;
                        } else {
                            if (playerVelocity.y > 0.0f) {
                                // Head bonk
                                player->position.y = tempPlatform.Bottom() - (player->size.y / 2.0f);
                                playerVelocity.y = 0.0f;
                            } else if (playerVelocity.y < 0.0f) {
                                // Land on feet
                                player->position.y = tempPlatform.Top() + (player->size.y / 2.0f);
                                playerVelocity.y = 0.0f;
                                isGrounded = true;
                            }
                        }
                    }
                }
            }
        }
    };

    // --- 5. EXECUTE PHYSICS (Split Axis) ---
    // Move X -> Check
    player->position.x += playerVelocity.x * deltaTime;
    checkCollisions(true);

    // Move Y -> Check
    player->position.y += playerVelocity.y * deltaTime;
    checkCollisions(false);

    // --- 6. CAMERA ---
    camera->setPosition(player->position);
    camera->update();
}

void Game::render() {
    glClear(GL_COLOR_BUFFER_BIT);

    // Disable Depth Test (Strictly 2D)
    glDisable(GL_DEPTH_TEST);
    glDisable(GL_CULL_FACE);

    shader->use();

    // Setup Camera & Projection
    glm::mat4 projection = glm::ortho(0.0f, 800.0f, 0.0f, 600.0f, -10.0f, 10.0f);
    glm::mat4 view = camera->getViewMatrix();

    unsigned int modelLoc = glGetUniformLocation(shader->ID, "model");
    unsigned int viewLoc  = glGetUniformLocation(shader->ID, "view");
    unsigned int projLoc  = glGetUniformLocation(shader->ID, "projection");
    unsigned int spriteRectLoc = glGetUniformLocation(shader->ID, "spriteRect");
    unsigned int isPlayerLoc = glGetUniformLocation(shader->ID, "isPlayer");
    unsigned int solidColorLoc = glGetUniformLocation(shader->ID, "solidColor");

    glUniformMatrix4fv(viewLoc, 1, GL_FALSE, glm::value_ptr(view));
    glUniformMatrix4fv(projLoc, 1, GL_FALSE, glm::value_ptr(projection));

    glBindVertexArray(VAO);

    // --- DRAW 1: THE PLAYER ---
    glUniform1i(isPlayerLoc, 1);

    // Default Visual Size
    float visualHeight = 100.0f;
    float visualWidth = 100.0f; // This will change dynamically below

    // Calculate Sprite Frame & UVs
    glm::vec4 spriteData = glm::vec4(0,0,1,1);

    if (spriteResources && !currentFrames->empty()) {
        const Frame& f = spriteResources->getFrame((*currentFrames)[currentFrameIndex]);
        spriteData = glm::vec4(f.offset.x, f.offset.y, f.size.x, f.size.y);

        // --- ASPECT RATIO FIX (THE DASH FIX) ---
        // Calculate the ratio of the sprite frame itself (e.g., 112px / 56px = 2.0)
        // We use the raw sheet dimensions to get back to pixel units for accurate ratio
        float framePixelW = f.size.x * spriteResources->sheetWidth;
        float framePixelH = f.size.y * spriteResources->sheetHeight;

        if (framePixelH > 0) {
            float aspectRatio = framePixelW / framePixelH;
            // Stretch the visual width to match the sprite's ratio
            visualWidth = visualHeight * aspectRatio;
        }
    }

    glUniform4f(spriteRectLoc, spriteData.x, spriteData.y, spriteData.z, spriteData.w);

    if (player) {
        glm::mat4 modelPlayer = glm::mat4(1.0f);

        // "Feet-First" Positioning
        float pixelPaddingBottom = 8.0f;
        float hitboxBottom = player->position.y - (player->size.y / 2.0f);
        float finalYPosition = hitboxBottom + (visualHeight / 2.0f) - pixelPaddingBottom;

        modelPlayer = glm::translate(modelPlayer, glm::vec3(player->position.x, finalYPosition, 0.0f));

        // Use the DYNAMIC visualWidth here
        modelPlayer = glm::scale(modelPlayer, glm::vec3(visualWidth * playerDirection, visualHeight, 1.0f));

        glUniformMatrix4fv(modelLoc, 1, GL_FALSE, glm::value_ptr(modelPlayer));
        glDrawArrays(GL_TRIANGLES, 0, 6);
    }

    // --- DRAW 2: THE TILEMAP ---
    glUniform1i(isPlayerLoc, 0);
    glUniform4f(solidColorLoc, 0.8f, 0.2f, 0.2f, 1.0f); // Red Color
    glUniform4f(spriteRectLoc, 0.0f, 0.0f, 1.0f, 1.0f);

    for (int y = 0; y < mapHeight; y++) {
        for (int x = 0; x < mapWidth; x++) {

            if (levelMap[y * mapWidth + x] == 1) {
                glm::mat4 modelPlat = glm::mat4(1.0f);

                // Inverted Y Logic for Map
                float posX = (x * tileSize) + (tileSize / 2.0f);
                float posY = ((mapHeight - 1 - y) * tileSize) + (tileSize / 2.0f);

                modelPlat = glm::translate(modelPlat, glm::vec3(posX, posY, 0.0f));
                modelPlat = glm::scale(modelPlat, glm::vec3(tileSize, tileSize, 1.0f));

                glUniformMatrix4fv(modelLoc, 1, GL_FALSE, glm::value_ptr(modelPlat));
                glDrawArrays(GL_TRIANGLES, 0, 6);
            }
        }
    }

    SDL_GL_SwapWindow(window);
}

void Game::clean() {
    delete camera; delete shader; if (player) delete player; if (spriteResources) delete spriteResources;
    glDeleteVertexArrays(1, &VAO); glDeleteBuffers(1, &VBO);
    SDL_GL_DeleteContext(context); SDL_DestroyWindow(window); SDL_Quit();
}
