#version 330 core
layout (location = 0) in vec3 aPos;
layout (location = 1) in vec3 aNormal;
layout (location = 2) in vec2 aTexCoords; // BARU: Tangkap lokasi koordinat tekstur dari Mesh.h

uniform mat4 model;
uniform mat4 view;
uniform mat4 projection;

// Efek khusus: hovering
uniform float time;
uniform bool useHover;

out vec3 FragPos;
out vec3 Normal;
out vec2 TexCoords; // BARU: Oper koordinat tekstur ke Fragment Shader

void main() {
    // 1. Terapkan modifikasi posisi (Bermain dengan Vertex Shader -> Poin 2a)
    vec3 updatedPos = aPos;
    if (useHover) {
        updatedPos.y += sin(time * 3.0) * 0.15; // Objek naik-turun berdasarkan sinus waktu
    }

    FragPos = vec3(model * vec4(updatedPos, 1.0));
    Normal = mat3(transpose(inverse(model))) * aNormal;
    TexCoords = aTexCoords; // BARU
    
    gl_Position = projection * view * vec4(FragPos, 1.0);
}