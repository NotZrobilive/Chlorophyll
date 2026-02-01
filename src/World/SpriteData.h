#pragma once
#include <glm/glm.hpp>
#include <string>
#include <map>
#include <stdexcept>

// Struct to hold the UV coordinates and size of one single frame
struct Frame {
    // These are the UV coordinates (0.0 to 1.0) on the sheet
    glm::vec2 offset;   // Top-left UV coordinate (u, v)
    glm::vec2 size;     // UV size (width/height of the frame in the sheet)
};

class SpriteData {
public:
    std::map<std::string, Frame> frames;
    int sheetWidth = 0;
    int sheetHeight = 0;

    // Retrieve a frame, throwing an error if the name is not found
    const Frame& getFrame(const std::string& name) const {
        if (frames.count(name) == 0) {
            throw std::runtime_error("Sprite frame not found: " + name);
        }
        return frames.at(name);
    }
};