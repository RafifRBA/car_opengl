#ifndef MODEL_H
#define MODEL_H

#include <glad/glad.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <assimp/Importer.hpp>
#include <assimp/scene.h>
#include <assimp/postprocess.h>

#include "Mesh.h"
#include "Shader.h"

#include <string>
#include <fstream>
#include <sstream>
#include <iostream>
#include <map>
#include <vector>

// Fungsi helper untuk load tekstur 2D menggunakan stb_image
unsigned int TextureFromFile(const char *path, const std::string &directory);

class Model
{
public:
    std::vector<Texture> textures_loaded; // Cache untuk menghindari load ulang tekstur yang sama [cite: 509]
    std::vector<Mesh> meshes;             // Kumpulan mesh pembentuk mobil [cite: 507]
    std::string directory;

    Model(std::string const &path)
    {
        loadModel(path);
    }

    // Menggambar model dengan melooping semua mesh di dalamnya [cite: 510, 522]
    void Draw(Shader &shader)
    {
        for (unsigned int i = 0; i < meshes.size(); i++)
            meshes[i].Draw(shader);
    }

private:
    // Fungsi inisialisasi Assimp untuk membaca file .obj
    void loadModel(std::string const &path)
    {
        Assimp::Importer importer;
        // Baca file dan lakukan triangulasi otomatis + flip koordinat UV tekstur
        const aiScene *scene = importer.ReadFile(path, aiProcess_Triangulate | aiProcess_GenSmoothNormals | aiProcess_FlipUVs | aiProcess_CalcTangentSpace);

        if (!scene || scene->mFlags & AI_SCENE_FLAGS_INCOMPLETE || !scene->mRootNode)
        {
            std::cerr << "ERROR::ASSIMP:: " << importer.GetErrorString() << std::endl;
            return;
        }
        directory = path.substr(0, path.find_last_of('/'));

        // Mulai memproses node paling atas secara rekursif [cite: 510]
        processNode(scene->mRootNode, scene);
    }

    // Memproses node Assimp secara rekursif [cite: 510]
    void processNode(aiNode *node, const aiScene *scene)
    {
        // Proses semua mesh yang ada di node ini (jika ada) [cite: 510]
        for (unsigned int i = 0; i < node->mNumMeshes; i++)
        {
            aiMesh *mesh = scene->mMeshes[node->mMeshes[i]];
            meshes.push_back(processMesh(mesh, scene));
        }
        // Rekursi untuk memproses setiap anak dari node ini [cite: 510]
        for (unsigned int i = 0; i < node->mNumChildren; i++)
        {
            processNode(node->mChildren[i], scene);
        }
    }

    // Mengonversi data aiMesh dari Assimp menjadi objek Mesh buatan kita [cite: 508]
    Mesh processMesh(aiMesh *mesh, const aiScene *scene)
    {
        std::vector<Vertex> vertices;
        std::vector<unsigned int> indices;
        std::vector<Texture> textures;

        // 1. Ekstrak data semua titik vertex (Posisi, Normal, dan UV) [cite: 186-187]
        for (unsigned int i = 0; i < mesh->mNumVertices; i++)
        {
            Vertex vertex;
            glm::vec3 vector;

            // Posisi koordinat
            vector.x = mesh->mVertices[i].x;
            vector.y = mesh->mVertices[i].y;
            vector.z = mesh->mVertices[i].z;
            vertex.Position = vector;

            // Vektor Normal (Penting untuk Phong Lighting!) [cite: 445, 449]
            if (mesh->HasNormals())
            {
                vector.x = mesh->mNormals[i].x;
                vector.y = mesh->mNormals[i].y;
                vector.z = mesh->mNormals[i].z;
                vertex.Normal = vector;
            }

            // Koordinat Tekstur/UV
            if (mesh->mTextureCoords[0])
            {
                glm::vec2 vec;
                vec.x = mesh->mTextureCoords[0][i].x;
                vec.y = mesh->mTextureCoords[0][i].y;
                vertex.TexCoords = vec;
            }
            else
            {
                vertex.TexCoords = glm::vec2(0.0f, 0.0f);
            }
            vertices.push_back(vertex);
        }

        // 2. Ekstrak data indeks/faces untuk EBO [cite: 188, 239]
        for (unsigned int i = 0; i < mesh->mNumFaces; i++)
        {
            aiFace face = mesh->mFaces[i];
            for (unsigned int j = 0; j < face.mNumIndices; j++)
                indices.push_back(face.mIndices[j]);
        }

        // 3. Ekstrak data material dan file tekstur bawaannya [cite: 486, 509]
        aiMaterial *material = scene->mMaterials[mesh->mMaterialIndex];

        // Load file baseColor sebagai Diffuse Map kita [cite: 337-338]
        std::vector<Texture> diffuseMaps = loadMaterialTextures(material, aiTextureType_DIFFUSE, "texture_diffuse");
        textures.insert(textures.end(), diffuseMaps.begin(), diffuseMaps.end());

        // Baca warna diffuse (Kd) dari material Mtl
        aiColor3D color(1.0f, 1.0f, 1.0f);
        material->Get(AI_MATKEY_COLOR_DIFFUSE, color);
        glm::vec3 diffuseColor(color.r, color.g, color.b);

        return Mesh(vertices, indices, textures, diffuseColor);
    }

    // Fungsi utilitas untuk mengecek dan membaca file gambar tekstur [cite: 509]
    std::vector<Texture> loadMaterialTextures(aiMaterial *mat, aiTextureType type, std::string typeName)
    {
        std::vector<Texture> textures;
        for (unsigned int i = 0; i < mat->GetTextureCount(type); i++)
        {
            aiString str;
            mat->GetTexture(type, i, &str);
            // Cek apakah tekstur sudah pernah di-load sebelumnya agar hemat RAM [cite: 509]
            bool skip = false;
            for (unsigned int j = 0; j < textures_loaded.size(); j++)
            {
                if (std::strcmp(textures_loaded[j].path.data(), str.C_Str()) == 0)
                {
                    textures.push_back(textures_loaded[j]);
                    skip = true;
                    break;
                }
            }
            if (!skip)
            { // Jika belum ada di cache, load gambarnya [cite: 509]
                Texture texture;
                texture.id = TextureFromFile(str.C_Str(), this->directory);
                texture.type = typeName;
                texture.path = str.C_Str();
                textures.push_back(texture);
                textures_loaded.push_back(texture); // Masukkan ke cache [cite: 509]
            }
        }
        return textures;
    }
};

// Fungsi murni OpenGL untuk generate ID objek tekstur dan upload ke GPU [cite: 318-325]
unsigned int TextureFromFile(const char *path, const std::string &directory)
{
    std::string filename = std::string(path);
    filename = directory + '/' + filename;

    unsigned int textureID;
    glGenTextures(1, &textureID); //

    int width, height, nrComponents;
    // Panggil helper dari stb_image.h di sini
    unsigned char *data = stbi_load(filename.c_str(), &width, &height, &nrComponents, 0);
    if (data)
    {
        GLenum format = 0; // Inisialisasi default untuk mencegah Run-Time Check Failure
        if (nrComponents == 1)
        {
            format = GL_RED;
        }
        else if (nrComponents == 2)
        {
            format = GL_RG;
        }
        else if (nrComponents == 3)
        {
            format = GL_RGB;
        }
        else if (nrComponents == 4)
        {
            format = GL_RGBA;
        }

        glBindTexture(GL_TEXTURE_2D, textureID); //
        // Alokasikan memori tekstur di VRAM GPU [cite: 323-324]
        if (format != 0)
        {
            glTexImage2D(GL_TEXTURE_2D, 0, format, width, height, 0, format, GL_UNSIGNED_BYTE, data);
            glGenerateMipmap(GL_TEXTURE_2D); //
        }

        // Memastikan single-channel shadow/grayscale map dibaca sebagai warna B/W di shader!
        if (nrComponents == 1)
        {
            GLint swizzleMask[] = {GL_RED, GL_RED, GL_RED, GL_RED};
            glTexParameteriv(GL_TEXTURE_2D, GL_TEXTURE_SWIZZLE_RGBA, swizzleMask);
        }

        // Set state pembungkus dan filter tekstur [cite: 321-323]
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

        stbi_image_free(data);
    }
    else
    {
        std::cerr << "Texture failed to load at path: " << filename << std::endl;
        stbi_image_free(data);
    }

    return textureID;
}
#endif