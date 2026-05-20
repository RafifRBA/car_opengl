#ifndef MESH_H
#define MESH_H

#include <glad/glad.h>
#include <glm/glm.hpp>
#include <string>
#include <vector>
#include "Shader.h"

// Struktur data untuk menampung atribut satu titik vertex
struct Vertex
{
    glm::vec3 Position;  // Koordinat 3D objek [cite: 186]
    glm::vec3 Normal;    // Diperlukan untuk kalkulasi Phong Lighting [cite: 186, 445]
    glm::vec2 TexCoords; // Koordinat mapping gambar tekstur [cite: 186]
};

// Struktur data untuk menyimpan informasi tekstur gambar
struct Texture
{
    unsigned int id;
    std::string type; // Contoh: "texture_diffuse" [cite: 337-338]
    std::string path; // Menyimpan path asli file gambarnya
};

class Mesh
{
public:
    std::vector<Vertex> vertices;
    std::vector<unsigned int> indices;
    std::vector<Texture> textures;
    glm::vec3 diffuseColor; // Menyimpan data warna base
    unsigned int VAO;

    Mesh(std::vector<Vertex> vertices, std::vector<unsigned int> indices, std::vector<Texture> textures, glm::vec3 color = glm::vec3(0.5f))
    {
        this->vertices = vertices;
        this->indices = indices;
        this->textures = textures;
        this->diffuseColor = color; // Assign color

        // Siapkan buffer di GPU saat objek mesh dibuat
        setupMesh();
    }

    // Fungsi untuk menggambar mesh ini ke layar
    void Draw(Shader &shader)
    {
        unsigned int diffuseNr = 1;
        unsigned int specularNr = 1;

        // Bind tekstur yang sesuai sebelum menggambar [cite: 96]
        bool hasDiffuse = false;
        for (unsigned int i = 0; i < textures.size(); i++)
        {
            glActiveTexture(GL_TEXTURE0 + i); // Aktifkan texture unit sebelum binding [cite: 77-78]

            std::string number;
            std::string name = textures[i].type;
            if (name == "texture_diffuse")
            {
                number = std::to_string(diffuseNr++);
                hasDiffuse = true;
            }
            else if (name == "texture_specular")
                number = std::to_string(specularNr++);

            // Kirim data unit tekstur ke sampler di fragment shader [cite: 10, 327]
            glUniform1i(glGetUniformLocation(shader.ID, (name + number).c_str()), i);
            glBindTexture(GL_TEXTURE_2D, textures[i].id); // [cite: 96, 320]
        }

        // Beri tahu shader apakah mesh ini memiliki tekstur
        glUniform1i(glGetUniformLocation(shader.ID, "hasTexture"), hasDiffuse ? 1 : 0);

        // Oper diffuseColor milik mesh ke shader (menggantikan objectColor)
        glUniform3f(glGetUniformLocation(shader.ID, "meshColor"), diffuseColor.x, diffuseColor.y, diffuseColor.z);

        // Gambar jaring-jaring 3D menggunakan data VAO [cite: 189-190, 237-238]
        glBindVertexArray(VAO);
        glDrawElements(GL_TRIANGLES, static_cast<unsigned int>(indices.size()), GL_UNSIGNED_INT, 0); // [cite: 97, 188, 238]
        glBindVertexArray(0);

        // Reset kembali ke state default jika sudah selesai draw
        glActiveTexture(GL_TEXTURE0);
    }

    // render data
    unsigned int VBO, EBO;

    // Fungsi sakti untuk inisialisasi semua VBO, VAO, dan EBO di GPU [cite: 8, 118-124, 189-190]
    void setupMesh()
    {
        glGenVertexArrays(1, &VAO); // [cite: 118]
        glGenBuffers(1, &VBO);      // [cite: 119]
        glGenBuffers(1, &EBO);      // [cite: 231]

        glBindVertexArray(VAO); // [cite: 121, 232]

        // Upload data vertex ke VRAM GPU [cite: 122-124, 133]
        glBindBuffer(GL_ARRAY_BUFFER, VBO);
        glBufferData(GL_ARRAY_BUFFER, vertices.size() * sizeof(Vertex), &vertices[0], GL_STATIC_DRAW);

        // Upload data index face ke VRAM GPU [cite: 233-235]
        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, EBO);
        glBufferData(GL_ELEMENT_ARRAY_BUFFER, indices.size() * sizeof(unsigned int), &indices[0], GL_STATIC_DRAW);

        // Beritahu GPU cara menginterpretasi susunan memori di dalam struct Vertex [cite: 125-128]
        // 1. Atribut Posisi (layout location = 0) [cite: 282]
        glEnableVertexAttribArray(0);
        glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void *)0);
        // 2. Atribut Normal (layout location = 1) [cite: 453]
        glEnableVertexAttribArray(1);
        glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void *)offsetof(Vertex, Normal));
        // 3. Atribut Koordinat Tekstur/UV (layout location = 2)
        glEnableVertexAttribArray(2);
        glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void *)offsetof(Vertex, TexCoords));

        glBindVertexArray(0);
    }
};
#endif