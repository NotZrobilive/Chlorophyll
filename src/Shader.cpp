#include "Shader.h"
#include <sstream>

// --- SDL_RWOPS FILE LOADER ---
// Uses SDL's robust file IO system to load files, including the ../assets fallback
std::string Shader::LoadFileContent(const char* path) {
    // 1. Try the current path
    SDL_RWops* rw = SDL_RWFromFile(path, "rb");
    
    if (rw == NULL) {
        // 2. Try the parent directory path (e.g., ../assets/shaders...)
        std::string parentPath = "../" + std::string(path);
        rw = SDL_RWFromFile(parentPath.c_str(), "rb");
    }

    if (rw == NULL) {
        std::cout << "[ERROR] Could not open file (SDL_RWops): " << path << " or " << "../" << path << std::endl;
        return ""; 
    }

    Sint64 size = SDL_RWsize(rw);
    if (size < 0) {
        SDL_RWclose(rw);
        std::cout << "[ERROR] Could not determine file size: " << path << std::endl;
        return "";
    }

    std::string content(size, '\0');
    Sint64 readTotal = SDL_RWread(rw, &content[0], 1, size);
    SDL_RWclose(rw);

    if (readTotal != size) {
        std::cout << "[ERROR] Read failure or incomplete read: " << path << std::endl;
        return "";
    }

    return content;
}


Shader::Shader(const char* vertexPath, const char* fragmentPath) {
    // 1. Retrieve the vertex/fragment source code using SDL's loader
    std::string vertexCode = LoadFileContent(vertexPath);
    std::string fragmentCode = LoadFileContent(fragmentPath);

    if (vertexCode.empty() || fragmentCode.empty()) {
        std::cout << "[ERROR] Shader compilation aborted due to empty source." << std::endl;
        ID = 0; // Set ID to 0 to prevent a segfault
        return;
    }
    
    const char* vShaderCode = vertexCode.c_str();
    const char * fShaderCode = fragmentCode.c_str();

    // 2. Compile shaders
    unsigned int vertex, fragment;
    
    // Vertex Shader
    vertex = glCreateShader(GL_VERTEX_SHADER);
    glShaderSource(vertex, 1, &vShaderCode, NULL);
    glCompileShader(vertex);
    checkCompileErrors(vertex, "VERTEX"); // <--- The linker is looking for this!

    // Fragment Shader
    fragment = glCreateShader(GL_FRAGMENT_SHADER);
    glShaderSource(fragment, 1, &fShaderCode, NULL);
    glCompileShader(fragment);
    checkCompileErrors(fragment, "FRAGMENT");

    // Shader Program
    ID = glCreateProgram();
    glAttachShader(ID, vertex);
    glAttachShader(ID, fragment);
    glLinkProgram(ID);
    checkCompileErrors(ID, "PROGRAM");

    // Delete the shaders as they're linked into our program now
    glDeleteShader(vertex);
    glDeleteShader(fragment);
}

void Shader::use() { 
    if (ID != 0) glUseProgram(ID); 
}

// --- LINKER FIX: DEFINITION OF checkCompileErrors ---
void Shader::checkCompileErrors(unsigned int shader, std::string type) {
    int success;
    char infoLog[1024];
    if (type != "PROGRAM") {
        glGetShaderiv(shader, GL_COMPILE_STATUS, &success);
        if (!success) {
            glGetShaderInfoLog(shader, 1024, NULL, infoLog);
            std::cout << "[ERROR] SHADER_COMPILATION_ERROR of type: " << type << "\n" << infoLog << "\n -- --------------------------------------------------- -- " << std::endl;
        }
    } else {
        glGetProgramiv(shader, GL_LINK_STATUS, &success);
        if (!success) {
            glGetProgramInfoLog(shader, 1024, NULL, infoLog);
            std::cout << "[ERROR] PROGRAM_LINKING_ERROR of type: " << type << "\n" << infoLog << "\n -- --------------------------------------------------- -- " << std::endl;
        }
    }
}

// --- LINKER FIX: DEFINITION OF UTILITY FUNCTIONS (Needed if Game.cpp uses them, but good practice anyway) ---
void Shader::setBool(const std::string &name, bool value) const {
    glUniform1i(glGetUniformLocation(ID, name.c_str()), (int)value); 
}
void Shader::setInt(const std::string &name, int value) const { 
    glUniform1i(glGetUniformLocation(ID, name.c_str()), value); 
}
void Shader::setFloat(const std::string &name, float value) const { 
    glUniform1f(glGetUniformLocation(ID, name.c_str()), value); 
}