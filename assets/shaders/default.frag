#version 450 core
out vec4 FragColor;

in vec2 TexCoord;

// Uniforms
uniform sampler2D ourTexture;
uniform vec4 spriteRect; 
uniform int isPlayer;    // 1 = Texture (Player), 0 = Color (Wall)
uniform vec4 solidColor; // The Red Color

void main()
{
    if (isPlayer == 1) {
        // --- DRAW PLAYER (TEXTURE) ---
        vec2 uv = vec2(
            spriteRect.x + TexCoord.x * spriteRect.z, 
            spriteRect.y + TexCoord.y * spriteRect.w
        );
        vec4 texColor = texture(ourTexture, uv);
        
        if(texColor.a < 0.1) discard;
        FragColor = texColor;
    } 
    else {
        // --- DRAW WALL (SOLID RED) ---
        FragColor = solidColor; 
    }
}