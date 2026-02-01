#version 450 core
layout (location = 0) in vec3 aPos;
layout (location = 1) in vec2 aTexCoord;

out vec2 TexCoord;

// The Holy Trinity of Matrices
uniform mat4 model;
uniform mat4 view;
uniform mat4 projection;

void main() {
    // Read this right-to-left:
    // 1. Take Position (aPos)
    // 2. Move it in the world (model)
    // 3. Move it relative to camera (view)
    // 4. Flatten it to screen (projection)
    gl_Position = projection * view * model * vec4(aPos, 1.0);
    
    TexCoord = aTexCoord;
}