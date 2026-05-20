#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"

#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <iostream>

// Include GLM untuk kalkulasi matriks transformasi [cite: 11, 165]
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

#include "Shader.h"
#include "Model.h"

// Konfigurasi ukuran window
const unsigned int SCR_WIDTH = 1280;
const unsigned int SCR_HEIGHT = 720;

// Variabel global untuk konfigurasi (Poin 4 Tugas)
int cameraMode = 0;          // 0=Orbit, 1=Front, 2=Isometric, 3=Top
bool isOrthographic = false; // Toggle perspektif / orthographic

// Konfigurasi material dan animasi (Poin 2)
int materialMode = 0; // 0=Plastik, 1=Logam, 2=Emas
bool isHovering = false;
bool isRotating = true;
int textureMode = 0; // Tambahan: mode tekstur

// Variabel global untuk Zooming
float fov = 45.0f;

// Callback ketika ukuran window diubah agar isi layar menyesuaikan secara proporsional
void framebuffer_size_callback(GLFWwindow *window, int width, int height)
{
    glViewport(0, 0, width, height);
}

// Callback untuk mendeteksi scroll mouse (Zoom)
void scroll_callback(GLFWwindow *window, double xoffset, double yoffset)
{
    fov -= (float)yoffset * 3.0f; // Kecepatan zoom
    if (fov < 5.0f)
        fov = 5.0f; // Maksimal zoom in
    if (fov > 75.0f)
        fov = 75.0f; // Maksimal zoom out
}

// Callback untuk mendeteksi input keyboard
void key_callback(GLFWwindow *window, int key, int scancode, int action, int mods)
{
    if (action == GLFW_PRESS)
    {
        if (key == GLFW_KEY_ESCAPE)
            glfwSetWindowShouldClose(window, true);
        if (key == GLFW_KEY_1)
            cameraMode = 0; // Orbit otomatis
        if (key == GLFW_KEY_2)
            cameraMode = 1; // Tampak Depan
        if (key == GLFW_KEY_3)
            cameraMode = 2; // Tampak Isometrik
        if (key == GLFW_KEY_4)
            cameraMode = 3; // Tampak Atas
        if (key == GLFW_KEY_P)
            isOrthographic = !isOrthographic; // Switch proyeksi

        // Pilihan Material dan status
        if (key == GLFW_KEY_M)
            materialMode = (materialMode + 1) % 3; // Ganti material
        if (key == GLFW_KEY_H)
            isHovering = !isHovering; // Toggle anim hover
        if (key == GLFW_KEY_R)
            isRotating = !isRotating; // Toggle anim rotasi
        if (key == GLFW_KEY_T)
            textureMode = (textureMode + 1) % 5; // Ganti tekstur (Main, Blue, Red, Yellow, White)
    }
}

int main()
{
    std::cout << "DEBUG: Start of main()" << std::endl;
    // 1. Inisialisasi GLFW [cite: 171-174]
    std::cout << "Mencoba inisialisasi GLFW..." << std::endl;
    if (!glfwInit())
    {
        std::cout << "GAGAL inisialisasi GLFW!" << std::endl;
        return -1;
    }
    std::cout << "GLFW Berhasil!" << std::endl;
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

    // 2. Buat Window [cite: 175-177]
    GLFWwindow *window = glfwCreateWindow(SCR_WIDTH, SCR_HEIGHT, "Tugas TVG - Nissan GTR R32", nullptr, nullptr);
    if (!window)
    {
        std::cerr << "Gagal membuat window GLFW" << std::endl;
        glfwTerminate();
        return -1;
    }
    glfwMakeContextCurrent(window); //

    // Daftarkan callback keyboard dan mouse
    glfwSetKeyCallback(window, key_callback);
    glfwSetFramebufferSizeCallback(window, framebuffer_size_callback);
    glfwSetScrollCallback(window, scroll_callback);

    // 3. Inisialisasi GLAD [cite: 179-181]
    if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress))
    {
        std::cerr << "Gagal inisialisasi GLAD" << std::endl;
        return -1;
    }

    // 4. Aktifkan Global State Depth Testing [cite: 182]
    glEnable(GL_DEPTH_TEST);

    // 5. Build dan Kompilasi Shader Class [cite: 9, 298-313]
    Shader ourShader("shaders/shader.vert", "shaders/shader.frag");

    // 6. Load Model Mobil via Assimp [cite: 14, 515]
    // Jalur file relatif terhadap root folder proyek kamu
    Model ourModel("assets/NissanR32/nissan_gtr_32_EXP.obj");

    // Load berbagai tekstur untuk fitur ganti warna (Tombol T)
    unsigned int texMain = TextureFromFile("Main_Atlas.png", "assets/NissanR32/textures");
    unsigned int texBlue = TextureFromFile("Blue_Atlas.png", "assets/NissanR32/textures");
    unsigned int texRed = TextureFromFile("Red_Atlas.png", "assets/NissanR32/textures");
    unsigned int texYellow = TextureFromFile("Yellow_Atlas.png", "assets/NissanR32/textures");
    unsigned int texWhite = TextureFromFile("White_Atlas.png", "assets/NissanR32/textures");
    unsigned int nissanTextures[] = {texMain, texBlue, texRed, texYellow, texWhite};
    int lastTextureMode = 0;

    // Konfigurasi Posisi Sumber Cahaya & Kamera Dasar untuk Phong Model [cite: 445]
    glm::vec3 lightPos(5.0f, 10.0f, 5.0f);
    glm::vec3 lightColor(1.0f, 1.0f, 1.0f);  // Cahaya putih terang [cite: 403-404]
    glm::vec3 objectColor(0.8f, 0.2f, 0.2f); // Warna dasar bodi jika tekstur tidak ter-load [cite: 404]

    // --- RENDER LOOP --- [cite: 150-159]
    while (!glfwWindowShouldClose(window))
    {
        float timeValue = glfwGetTime();

        // Input Handling sederhana (Tekan ESC untuk keluar) [cite: 151]
        if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS)
            glfwSetWindowShouldClose(window, true);

        // Clear Screen & Depth Buffer setiap frame [cite: 153-154]
        glClearColor(0.05f, 0.05f, 0.07f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        // Update tekstur jika ada perubahan dari input (Tombol T)
        if (textureMode != lastTextureMode)
        {
            lastTextureMode = textureMode;
            for (unsigned int i = 0; i < ourModel.meshes.size(); i++)
            {
                for (unsigned int j = 0; j < ourModel.meshes[i].textures.size(); j++)
                {
                    if (ourModel.meshes[i].textures[j].type == "texture_diffuse")
                    {
                        ourModel.meshes[i].textures[j].id = nissanTextures[textureMode];
                    }
                }
            }
        }

        // Aktifkan Shader [cite: 155, 313]
        ourShader.use();

        // Animasikan posisi cahaya berputar mengelilingi mobil agar material & specular terlihat jelas! (Poin 2b)
        lightPos = glm::vec3(sin(timeValue * 1.5f) * 8.0f, 5.0f, cos(timeValue * 1.5f) * 8.0f);

        // 7. Kirim data Uniform Lighting ke Fragment Shader [cite: 393, 445]
        ourShader.setVec3("lightPos", lightPos);
        ourShader.setVec3("lightColor", lightColor);
        ourShader.setVec3("objectColor", objectColor);

        // Mengirim waktu berjalan ke shader
        ourShader.setFloat("time", timeValue);

        // 7. Pengaturan Kamera (View Matrix) berdasarkan input (POIN 4 Tugas)
        glm::vec3 cameraPos;
        if (cameraMode == 0)
            cameraPos = glm::vec3(sin(timeValue) * 10.0f, 3.0f, cos(timeValue) * 10.0f); // Orbit
        else if (cameraMode == 1)
            cameraPos = glm::vec3(0.0f, 1.0f, 10.0f); // Front
        else if (cameraMode == 2)
            cameraPos = glm::vec3(8.0f, 6.0f, 8.0f); // Isometric
        else if (cameraMode == 3)
            cameraPos = glm::vec3(0.0f, 12.0f, 0.1f); // Top

        ourShader.setVec3("viewPos", cameraPos);
        glm::mat4 view = glm::lookAt(cameraPos, glm::vec3(0.0f, 0.0f, 0.0f), glm::vec3(0.0f, 1.0f, 0.0f));

        // 8. Pengaturan Lensa (Projection Matrix) berdasarkan input (POIN 4 Tugas)
        glm::mat4 projection;

        // Ambil ukuran window aktual supaya window bebas di-resize tanpa gepeng/stretching layarnya
        int currentW, currentH;
        glfwGetFramebufferSize(window, &currentW, &currentH);
        float aspect = (float)currentW / (float)(currentH > 0 ? currentH : 1);

        if (isOrthographic)
        {
            projection = glm::ortho(-5.0f * aspect, 5.0f * aspect, -5.0f, 5.0f, 0.1f, 100.0f);
        }
        else
        {
            projection = glm::perspective(glm::radians(fov), aspect, 0.1f, 100.0f);
        }

        ourShader.setMat4("projection", projection);
        ourShader.setMat4("view", view);

        // 9. MENGGAMBAR 1 MODEL SAJA DENGAN MATERIAL DINAMIS (POIN 2b)
        // Kita menggunakan keyboard 'M' untuk mengganti material, 'H' untuk hover, dan 'R' untuk rotasi

        glm::mat4 model = glm::mat4(1.0f);
        model = glm::translate(model, glm::vec3(0.0f, -0.5f, 0.0f));

        if (isRotating)
        {
            model = glm::rotate(model, timeValue * glm::radians(30.0f), glm::vec3(0.0f, 1.0f, 0.0f));
        }
        else
        {
            model = glm::rotate(model, glm::radians(45.0f), glm::vec3(0.0f, 1.0f, 0.0f)); // Posisi diam estetik
        }

        model = glm::scale(model, glm::vec3(1.0f));
        ourShader.setMat4("model", model);

        ourShader.setInt("useHover", isHovering ? 1 : 0);

        // Tentukan Material berdasarkan `materialMode`
        if (materialMode == 0)
        {
            // Material Plastik Matte
            ourShader.setFloat("materialShininess", 16.0f);
            ourShader.setVec3("materialSpecular", glm::vec3(0.2f, 0.2f, 0.2f));
        }
        else if (materialMode == 1)
        {
            // Material Logam Terang
            ourShader.setFloat("materialShininess", 128.0f);
            ourShader.setVec3("materialSpecular", glm::vec3(1.0f, 1.0f, 1.0f));
        }
        else if (materialMode == 2)
        {
            // Material Emas / Gold
            ourShader.setFloat("materialShininess", 64.0f);
            ourShader.setVec3("materialSpecular", glm::vec3(1.0f, 0.8f, 0.2f));
        }

        ourModel.Draw(ourShader);

        // Swap buffers & ambil event input [cite: 158-159]
        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    // Alokasi memori bersih setelah window ditutup [cite: 136]
    glfwTerminate();
    return 0;
}