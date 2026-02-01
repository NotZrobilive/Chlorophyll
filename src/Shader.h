#pragma once
#include <string>
#include <fstream>
#include <sstream>
#include <iostream>
#include <SDL2/SDL.h> // We need SDL for RWops
#define GL_GLEXT_PROTOTYPES 
#include <SDL2/SDL_opengl.h>

class Shader {
public:
    GLuint ID; 

    Shader(const char* vertexPath, const char* fragmentPath);
    void use();
    
    // (Utility functions for uniforms can stay)
    void setBool(const std::string &name, bool value) const;
    void setInt(const std::string &name, int value) const;
    void setFloat(const std::string &name, float value) const;

private:
    std::string LoadFileContent(const char* path); // New helper
    void checkCompileErrors(unsigned int shader, std::string type);
};