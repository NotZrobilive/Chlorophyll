#pragma once
#include <glm/glm.hpp>

class GameObject {
public:
    // Constructor
    GameObject(glm::vec2 pos, glm::vec2 size) 
        : position(pos), size(size) {}
    
    // Core data
    glm::vec2 position; // Center of the object
    glm::vec2 size;     // Width and Height

    // AABB Edge Calculations (The math for finding the box boundaries)
    // We subtract/add half the size to get the corner coordinates
    float Left() const { return position.x - size.x / 2.0f; }
    float Right() const { return position.x + size.x / 2.0f; }
    float Top() const { return position.y + size.y / 2.0f; }
    float Bottom() const { return position.y - size.y / 2.0f; }
};