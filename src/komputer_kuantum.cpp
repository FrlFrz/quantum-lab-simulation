#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <stb_image.h>

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

// Pastikan include ini mengarah ke header LearnOpenGL yang sudah Anda siapkan
#include <learnopengl/shader_m.h> 
#include <learnopengl/camera.h>
#include <learnopengl/model.h>

// IMGui
#include "imgui/imgui.h" // Sesuaikan path-nya jika Anda menaruhnya di tempat lain
#include "imgui/imgui_impl_glfw.h"
#include "imgui/imgui_impl_opengl3.h"

#include <iostream>

void framebuffer_size_callback(GLFWwindow* window, int width, int height);
void mouse_callback(GLFWwindow* window, double xpos, double ypos);
void scroll_callback(GLFWwindow* window, double xoffset, double yoffset);
void processInput(GLFWwindow *window);
unsigned int loadTexture(const char *path);

// Pengaturan layar
const unsigned int SCR_WIDTH = 1280;
const unsigned int SCR_HEIGHT = 720;

// Inisialisasi Kamera (Posisi awal sedikit mundur agar model terlihat)
Camera camera(glm::vec3(0.0f, 1.65f, 3.0f));
float lastX = SCR_WIDTH / 2.0f;
float lastY = SCR_HEIGHT / 2.0f;
bool firstMouse = true;

// Timing untuk pergerakan kamera yang mulus
float deltaTime = 0.0f;
float lastFrame = 0.0f;

unsigned int loadTexture(char const * path)
{
    unsigned int textureID;
    glGenTextures(1, &textureID);

    int width, height, nrComponents;
    unsigned char *data = stbi_load(path, &width, &height, &nrComponents, 0);
    if (data)
    {
        GLenum format;
        if (nrComponents == 1) format = GL_RED;
        else if (nrComponents == 3) format = GL_RGB;
        else if (nrComponents == 4) format = GL_RGBA;

        glBindTexture(GL_TEXTURE_2D, textureID);
        glTexImage2D(GL_TEXTURE_2D, 0, format, width, height, 0, format, GL_UNSIGNED_BYTE, data);
        glGenerateMipmap(GL_TEXTURE_2D);

        // Setting wrapping & filter
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

        // Mempertajam tekstur saat dilihat dari sudut miring agar tidak "berenang"
        float maxAnisotropy;
        glGetFloatv(0x84FF, &maxAnisotropy); // 0x84FF adalah kode GL_MAX_TEXTURE_MAX_ANISOTROPY_EXT
        glTexParameterf(GL_TEXTURE_2D, 0x84FE, maxAnisotropy); // 0x84FE adalah GL_TEXTURE_MAX_ANISOTROPY_EXT
        
        stbi_image_free(data);
    }
    else
    {
        std::cout << "Gagal memuat tekstur pada path: " << path << std::endl;
        stbi_image_free(data);
    }

    return textureID;
}

int main()
{
    glfwInit();
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

    // glfwWindowHint(GLFW_MAXIMIZED, GLFW_TRUE);

    GLFWwindow* window = glfwCreateWindow(SCR_WIDTH, SCR_HEIGHT, "Quantum Lab Simulation", NULL, NULL);
    if (window == NULL)
    {
        std::cout << "Failed to create GLFW window" << std::endl;
        glfwTerminate();
        return -1;
    }
    glfwMakeContextCurrent(window);
    glfwSwapInterval(1); // Mengunci FPS agar layar tidak patah/robek
    glfwSetFramebufferSizeCallback(window, framebuffer_size_callback);

    glfwSetFramebufferSizeCallback(window, framebuffer_size_callback);
    glfwSetCursorPosCallback(window, mouse_callback);
    glfwSetScrollCallback(window, scroll_callback);

    // Kunci kursor mouse di dalam window
    glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);

    // --- 2. INISIALISASI GLAD ---
    if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress))
    {
        std::cout << "Failed to initialize GLAD" << std::endl;
        return -1;
    }

    // --- 3. PENGATURAN OPENGL GLOBAL ---
    glEnable(GL_DEPTH_TEST);
    
    // --- TAMBAHAN BARU: MENGAKTIFKAN KACA/HOLOGRAM ---
    glEnable(GL_BLEND); // Aktifkan mode percampuran warna
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    // glDisable(GL_CULL_FACE);
    stbi_set_flip_vertically_on_load(false);

    // --- 4. PERSIAPAN SHADER & MODEL ---
    // Memuat shader
    Shader pbrShader("src/pbr.vs", "src/pbr.fs");

    // Memuat model 3D
    Model quantumComputer("models/quantum-baru/scene.gltf");
    Model serverRack("models/server-racking/scene.gltf");
    Model compDesk("models/comp-desk/scene.gltf");
    Model gasCylinder("models/tabung-oksigen/scene.gltf");
    Model whiteboardAsset("models/whiteboard/scene.gltf");
    Model labDoor("models/pintu/scene.gltf");

    // Posisikan 4 lampu mengelilingi model (Asumsi model di titik 0,0,-5)
    glm::vec3 lightPositions[] = {
        glm::vec3(-5.0f,  5.0f, -0.0f),
        glm::vec3( 5.0f,  5.0f, -0.0f),
        glm::vec3(-5.0f, -5.0f, -10.0f),
        glm::vec3( 5.0f, -5.0f, -10.0f),
    };
    // Warna cahaya (putih sangat terang)
    glm::vec3 lightColors[] = {
        glm::vec3(250.0f, 320.0f, 400.0f), // Lampu 1: Putih Kebiruan / Cyan pucat
        glm::vec3(250.0f, 320.0f, 400.0f), // Lampu 2
        glm::vec3(250.0f, 320.0f, 400.0f), // Lampu 3
        glm::vec3(250.0f, 320.0f, 400.0f)   
    };

    float floorVertices[] = {
        // Posisi (x, y, z)      // Normal (atas)    // UV (Tekstur)
        20.0f, 0.0f,  20.0f,    0.0f, 1.0f, 0.0f,   10.0f, 0.0f,
        -20.0f, 0.0f,  20.0f,    0.0f, 1.0f, 0.0f,   0.0f,  0.0f,
        -20.0f, 0.0f, -20.0f,    0.0f, 1.0f, 0.0f,   0.0f,  10.0f,

        20.0f, 0.0f,  20.0f,    0.0f, 1.0f, 0.0f,   10.0f, 0.0f,
        -20.0f, 0.0f, -20.0f,    0.0f, 1.0f, 0.0f,   0.0f,  10.0f,
        20.0f, 0.0f, -20.0f,    0.0f, 1.0f, 0.0f,   10.0f, 10.0f
    };

    float cubeVertices[] = {
        // Posisi              // Normal             // UV
        -0.5f, -0.5f, -0.5f,  0.0f,  0.0f, -1.0f,  0.0f, 0.0f,
        0.5f, -0.5f, -0.5f,  0.0f,  0.0f, -1.0f,  1.0f, 0.0f,
        0.5f,  0.5f, -0.5f,  0.0f,  0.0f, -1.0f,  1.0f, 1.0f,
        0.5f,  0.5f, -0.5f,  0.0f,  0.0f, -1.0f,  1.0f, 1.0f,
        -0.5f,  0.5f, -0.5f,  0.0f,  0.0f, -1.0f,  0.0f, 1.0f,
        -0.5f, -0.5f, -0.5f,  0.0f,  0.0f, -1.0f,  0.0f, 0.0f,

        -0.5f, -0.5f,  0.5f,  0.0f,  0.0f,  1.0f,  0.0f, 0.0f,
        0.5f, -0.5f,  0.5f,  0.0f,  0.0f,  1.0f,  1.0f, 0.0f,
        0.5f,  0.5f,  0.5f,  0.0f,  0.0f,  1.0f,  1.0f, 1.0f,
        0.5f,  0.5f,  0.5f,  0.0f,  0.0f,  1.0f,  1.0f, 1.0f,
        -0.5f,  0.5f,  0.5f,  0.0f,  0.0f,  1.0f,  0.0f, 1.0f,
        -0.5f, -0.5f,  0.5f,  0.0f,  0.0f,  1.0f,  0.0f, 0.0f,

        -0.5f,  0.5f,  0.5f, -1.0f,  0.0f,  0.0f,  1.0f, 0.0f,
        -0.5f,  0.5f, -0.5f, -1.0f,  0.0f,  0.0f,  1.0f, 1.0f,
        -0.5f, -0.5f, -0.5f, -1.0f,  0.0f,  0.0f,  0.0f, 1.0f,
        -0.5f, -0.5f, -0.5f, -1.0f,  0.0f,  0.0f,  0.0f, 1.0f,
        -0.5f, -0.5f,  0.5f, -1.0f,  0.0f,  0.0f,  0.0f, 0.0f,
        -0.5f,  0.5f,  0.5f, -1.0f,  0.0f,  0.0f,  1.0f, 0.0f,

        0.5f,  0.5f,  0.5f,  1.0f,  0.0f,  0.0f,  1.0f, 0.0f,
        0.5f,  0.5f, -0.5f,  1.0f,  0.0f,  0.0f,  1.0f, 1.0f,
        0.5f, -0.5f, -0.5f,  1.0f,  0.0f,  0.0f,  0.0f, 1.0f,
        0.5f, -0.5f, -0.5f,  1.0f,  0.0f,  0.0f,  0.0f, 1.0f,
        0.5f, -0.5f,  0.5f,  1.0f,  0.0f,  0.0f,  0.0f, 0.0f,
        0.5f,  0.5f,  0.5f,  1.0f,  0.0f,  0.0f,  1.0f, 0.0f,

        -0.5f, -0.5f, -0.5f,  0.0f, -1.0f,  0.0f,  0.0f, 1.0f,
        0.5f, -0.5f, -0.5f,  0.0f, -1.0f,  0.0f,  1.0f, 1.0f,
        0.5f, -0.5f,  0.5f,  0.0f, -1.0f,  0.0f,  1.0f, 0.0f,
        0.5f, -0.5f,  0.5f,  0.0f, -1.0f,  0.0f,  1.0f, 0.0f,
        -0.5f, -0.5f,  0.5f,  0.0f, -1.0f,  0.0f,  0.0f, 0.0f,
        -0.5f, -0.5f, -0.5f,  0.0f, -1.0f,  0.0f,  0.0f, 1.0f,

        -0.5f,  0.5f, -0.5f,  0.0f,  1.0f,  0.0f,  0.0f, 1.0f,
        0.5f,  0.5f, -0.5f,  0.0f,  1.0f,  0.0f,  1.0f, 1.0f,
        0.5f,  0.5f,  0.5f,  0.0f,  1.0f,  0.0f,  1.0f, 0.0f,
        0.5f,  0.5f,  0.5f,  0.0f,  1.0f,  0.0f,  1.0f, 0.0f,
        -0.5f,  0.5f,  0.5f,  0.0f,  1.0f,  0.0f,  0.0f, 0.0f,
        -0.5f,  0.5f, -0.5f,  0.0f,  1.0f,  0.0f,  0.0f, 1.0f
    };

    unsigned int cubeVAO, cubeVBO;
    glGenVertexArrays(1, &cubeVAO);
    glGenBuffers(1, &cubeVBO);

    glBindVertexArray(cubeVAO);
    glBindBuffer(GL_ARRAY_BUFFER, cubeVBO);
    glBufferData(GL_ARRAY_BUFFER, sizeof(cubeVertices), cubeVertices, GL_STATIC_DRAW);

    // Layout 0: Position
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)0);
    // Layout 1: Normal
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)(3 * sizeof(float)));
    // Layout 2: TexCoords
    glEnableVertexAttribArray(2);
    glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)(6 * sizeof(float)));

    glBindVertexArray(0);

    // 2. Buat variabel untuk VAO dan VBO
    unsigned int floorVAO, floorVBO;
    glGenVertexArrays(1, &floorVAO);
    glGenBuffers(1, &floorVBO);

    // 3. Ikat (Bind) dan kirim data ke GPU
    glBindVertexArray(floorVAO);
    glBindBuffer(GL_ARRAY_BUFFER, floorVBO);
    glBufferData(GL_ARRAY_BUFFER, sizeof(floorVertices), floorVertices, GL_STATIC_DRAW);

    // 4. Beri tahu OpenGL cara membaca deretan angka di atas
    // Atribut 0: Posisi (3 angka pertama)
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)0);

    // Atribut 1: Normal PBR (3 angka di tengah)
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)(3 * sizeof(float)));

    // Atribut 2: Koordinat Tekstur UV (2 angka terakhir)
    glEnableVertexAttribArray(2);
    glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)(6 * sizeof(float)));

    // 5. Lepaskan ikatan agar aman (opsional tapi praktik yang baik)
    glBindVertexArray(0);

    unsigned int floorTexture;
    glGenTextures(1, &floorTexture);
    glBindTexture(GL_TEXTURE_2D, floorTexture);

    // --- PENGATURAN WRAPPING (SANGAT PENTING UNTUK LANTAI) ---
    // GL_REPEAT membuat tekstur diulang-ulang jika bidangnya lebih besar dari gambar
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);	
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    // Pengaturan filter agar gambar tidak terlalu pecah saat dilihat dari dekat/jauh
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

    // // --- MEMUAT GAMBAR MENGGUNAKAN KODE ANDA ---
    int width, height, nrChannels;
    // Deklarasi PERTAMA (pakai unsigned char *)
    unsigned char *data = stbi_load("img/wall.jpg", &width, &height, &nrChannels, 0);

    if (data) {
        GLenum format = (nrChannels == 4) ? GL_RGBA : GL_RGB;
        glTexImage2D(GL_TEXTURE_2D, 0, format, width, height, 0, format, GL_UNSIGNED_BYTE, data);
        glGenerateMipmap(GL_TEXTURE_2D);
        
        // PENTING: Kosongkan variabel 'data' agar bisa dipakai lagi
        stbi_image_free(data); 
    } else {
        std::cout << "Gagal memuat tekstur lantai!" << std::endl;
    }

    unsigned int floorDiffuse = loadTexture("img/tekstur-lantai/floor_color.jpg");
    unsigned int floorNormal  = loadTexture("img/tekstur-lantai/floor_normal.jpg");
    unsigned int floorRough   = loadTexture("img/tekstur-lantai/floor_roughness.jpg");
    // langit-langit
    unsigned int wallColorTex = loadTexture("img/wall_color.jpg");
    // tembok
    unsigned int wallTexture = loadTexture("img/tekstur-tembok/wall_color.jpg");
    unsigned int wallNormalMap = loadTexture("img/tekstur-tembok/wall_normal.jpg");
    unsigned int wallRoughMap = loadTexture("img/tekstur-tembok/wall_roughness.jpg");
    // jendela
    // Load Tekstur Kaca Gelap Licin
    unsigned int darkGlassDiffuse = loadTexture("img/dark_color.jpg"); // Warna hitam/abu-abu sangat gelap
    unsigned int shinyGlassRough  = loadTexture("img/super_shiny.jpg"); // Gambar putih polos (agar Roughness = near 0)
    // layar hint
    stbi_set_flip_vertically_on_load(true);
    unsigned int hintTex = loadTexture("img/hint_layar1.png");
    stbi_set_flip_vertically_on_load(false);

    // --- INISIALISASI DEAR IMGUI ---
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO(); (void)io;
    ImGui::StyleColorsDark(); // Tema gelap, cocok untuk lab kuantum
    ImGui_ImplGlfw_InitForOpenGL(window, true);
    ImGui_ImplOpenGL3_Init("#version 330");

    // --- VARIABEL TRIGGER UI ---
    bool tampilkanInfo = false;

    // --- 5. RENDER LOOP ---
    while (!glfwWindowShouldClose(window))
    {
        // Hitung deltaTime (waktu per frame)
        float currentFrame = static_cast<float>(glfwGetTime());
        deltaTime = currentFrame - lastFrame;
        lastFrame = currentFrame;

        // Tangkap input keyboard
        processInput(window);

        // PAGAR PENGAMAN RUANGAN (AABB BOUNDING BOX)
        if (camera.Position.x < -5.7f) camera.Position.x = -5.7f;
        if (camera.Position.x >  5.7f) camera.Position.x =  5.7f;

        // Batas Tembok Depan dan Belakang (Sumbu Z)
        if (camera.Position.z < -9.5f) camera.Position.z = -9.5f;
        if (camera.Position.z >  3.5f) camera.Position.z =  3.5f;

        // Bersihkan layar dengan warna latar abu-abu gelap
        glClearColor(0.05f, 0.05f, 0.05f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        int currentWidth, currentHeight;
        glfwGetFramebufferSize(window, &currentWidth, &currentHeight);
        
        // 2. Cegah error pembagian dengan nol (jika user me-minimize window)
        if (currentHeight == 0) currentHeight = 1;
        
        // 3. Masukkan ke dalam matriks kamera
        glm::mat4 projection = glm::perspective(glm::radians(camera.Zoom), (float)currentWidth / (float)currentHeight, 0.1f, 1000.0f);

        glm::mat4 view = camera.GetViewMatrix();
        pbrShader.setMat4("projection", projection);
        pbrShader.setMat4("view", view);
        pbrShader.setVec3("camPos", camera.Position);

        // --- MULAI FRAME IMGUI ---
        ImGui_ImplOpenGL3_NewFrame();
        ImGui_ImplGlfw_NewFrame();
        ImGui::NewFrame();

        // Aktifkan shader yang baru dibuat

        // --- RENDERING LANTAI ---
        // 1. Set parameter khusus lantai
        pbrShader.setFloat("uvScale", 5.0f); // Nilai 5.0f membuat ubin/pola lantai lebih kecil dan rapat
        pbrShader.setFloat("metallic", 0.0f); // Lantai biasanya bukan logam
        
        pbrShader.setFloat("roughness", 0.12f); 

        // 2. Bind Tekstur PBR Lantai
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, floorDiffuse);
        pbrShader.setInt("texture_diffuse1", 0);

        glActiveTexture(GL_TEXTURE1);
        glBindTexture(GL_TEXTURE_2D, floorNormal);
        pbrShader.setInt("normalMap", 1);

        glActiveTexture(GL_TEXTURE2);
        glBindTexture(GL_TEXTURE_2D, floorRough);
        pbrShader.setInt("roughnessMap", 2);

        // 3. Gambar Lantai
        glm::mat4 floorModel = glm::mat4(1.0f);
        floorModel = glm::translate(floorModel, glm::vec3(0.0f, -0.5f, -2.9f));
        floorModel = glm::scale(floorModel, glm::vec3(12.5f, 1.0f, 14.f)); 
        pbrShader.setMat4("model", floorModel);

        glBindVertexArray(cubeVAO);
        glDrawArrays(GL_TRIANGLES, 0, 36);

        // 1. Matikan mode PBR khusus (agar model 3D kembali menggunakan material bawaannya)
        pbrShader.setBool("usePBRMaps", false); 
        glActiveTexture(GL_TEXTURE0); 
        pbrShader.setFloat("uvScale", 1.0f);

        // SULAP MATERIAL MENJADI LOGAM EMAS!
        // Metallic = 1.0 (Logam Penuh), Roughness = 0.2 (Halus/sedikit pantulan buram)
        pbrShader.setFloat("metallic", 0.9f); 
        pbrShader.setFloat("roughness", 0.2f);
        pbrShader.setFloat("ao", 1.0f);

        // Kirim data 4 lampu
        for (unsigned int i = 0; i < 4; ++i) {
            pbrShader.setVec3("lightPositions[" + std::to_string(i) + "]", lightPositions[i]);
            pbrShader.setVec3("lightColors[" + std::to_string(i) + "]", lightColors[i]);
        }

        // Kita buat 4 rak berjejer di setiap sisi
        int jumlahRak = 9;
        float jarakAntarRak = 0.8f; // Sesuaikan agar rak tidak saling bertabrakan

        for (int i = 0; i < jumlahRak; i++)
        {
            // Hitung posisi Z agar rak berbaris ke belakang
            // Dimulai dari z = -2.0f, lalu mundur terus sejauh jarakAntarRak
            float posisiZ = -2.0f - (i * jarakAntarRak); 

            // 1. RAK SEBELAH KIRI
            glm::mat4 serverKiri = glm::mat4(1.0f);
            // X = -2.5f (lebih dekat ke tengah), Y = 0.0f (lantai)
            serverKiri = glm::translate(serverKiri, glm::vec3(-2.5f, 1.0f, posisiZ));
            // Putar agar menghadap ke tengah lorong (menghadap kanan)
            serverKiri = glm::rotate(serverKiri, glm::radians(90.0f), glm::vec3(0.0f, 1.0f, 0.0f)); 
            serverKiri = glm::scale(serverKiri, glm::vec3(1.0f)); // Gunakan skala yang pas seperti gambar Anda
            
            pbrShader.setMat4("model", serverKiri);
            serverRack.Draw(pbrShader);


            // 2. RAK SEBELAH KANAN
            glm::mat4 serverKanan = glm::mat4(1.0f);
            // X = 2.5f (lebih dekat ke tengah)
            serverKanan = glm::translate(serverKanan, glm::vec3(2.5f, 1.0f, posisiZ));
            // Putar agar menghadap ke tengah lorong (menghadap kiri)
            serverKanan = glm::rotate(serverKanan, glm::radians(-90.0f), glm::vec3(0.0f, 1.0f, 0.0f)); 
            serverKanan = glm::scale(serverKanan, glm::vec3(1.0f)); 
            
            pbrShader.setMat4("model", serverKanan);
            serverRack.Draw(pbrShader);
        }

        // Set model dan render (Gunakan pengaturan skala yang sebelumnya sudah berhasil)
        glm::mat4 model = glm::mat4(1.0f);
        model = glm::translate(model, glm::vec3(0.0f, 2.0f, -5.0f));
        float scaleAmount = 2.5f;
        model = glm::scale(model, glm::vec3(scaleAmount)); 
        pbrShader.setMat4("model", model);

        quantumComputer.Draw(pbrShader);

        pbrShader.use();
        glBindVertexArray(cubeVAO); // Gunakan VAO kubus dasar

        // 1. Matikan PBR Maps
        pbrShader.setBool("usePBRMaps", false); 

        // Material Pipa (Logam Industri)
        pbrShader.setBool("usePBRMaps", true);
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, wallTexture); // Memakai gambar plaster putih
        pbrShader.setInt("texture_diffuse1", 0);

        // 3. KOSONGKAN SLOT NORMAL & ROUGHNESS MAP 
        // (Agar pipanya mulus, tidak berpori/kasar seperti tembok)
        glActiveTexture(GL_TEXTURE1);
        glBindTexture(GL_TEXTURE_2D, 0); 
        glActiveTexture(GL_TEXTURE2);
        glBindTexture(GL_TEXTURE_2D, 0); 

        // 4. SULAP GAMBAR PUTIH MENJADI BESI METALIK
        pbrShader.setFloat("metallic", 1.0f);   // 100% Logam (memantulkan cahaya sekitar)
        pbrShader.setFloat("roughness", 0.35f); // Agak licin tapi tidak seperti cermin

        // --- KONFIGURASI POSISI  ---
        float quantumX = 0.0f; // Terlihat dari gambar mesin Anda agak ke kanan
        float quantumZ = -5.0f; 
        float ceilingY = 3.5f; // Tinggi plafon

        pbrShader.use();
        glBindVertexArray(cubeVAO);

        // --- 1. PIPA VERTIKAL ---
        // Harus masuk sedikit ke dalam bagian perak atas mesin kuantum
        glm::mat4 verticalPipe = glm::mat4(1.0f);
        verticalPipe = glm::translate(verticalPipe, glm::vec3(quantumX, 4.2f, quantumZ)); 
        verticalPipe = glm::scale(verticalPipe, glm::vec3(0.4f, 2.5f, 0.4f)); 
        pbrShader.setMat4("model", verticalPipe);
        glDrawArrays(GL_TRIANGLES, 0, 36);

        // --- 2. PIPA HORIZONTAL UTAMA (Garis X) ---
        glm::mat4 pipeX = glm::mat4(1.0f);
        pipeX = glm::translate(pipeX, glm::vec3(0.0f, ceilingY, quantumZ)); 
        pipeX = glm::scale(pipeX, glm::vec3(20.0f, 0.2f, 0.2f)); 
        pbrShader.setMat4("model", pipeX);
        glDrawArrays(GL_TRIANGLES, 0, 36);

        // --- 3. PIPA HORIZONTAL PENILANG (Garis Z) ---
        glm::mat4 pipeZ = glm::mat4(1.0f);
        pipeZ = glm::translate(pipeZ, glm::vec3(quantumX, ceilingY - 0.1f, 0.0f)); 
        pipeZ = glm::scale(pipeZ, glm::vec3(0.3f, 0.3f, 20.0f)); 
        pbrShader.setMat4("model", pipeZ);
        glDrawArrays(GL_TRIANGLES, 0, 36);

        // --- KABEL-KABEL KECIL ---
        pbrShader.setVec3("albedo", glm::vec3(0.05f, 0.05f, 0.05f)); 
        pbrShader.setFloat("metallic", 0.0f);
        pbrShader.setFloat("roughness", 0.9f);

        for(int i = -1; i <= 1; i++) {
            glm::mat4 wire = glm::mat4(1.0f);
            wire = glm::translate(wire, glm::vec3(i * 0.1f, 2.0f, 0.5f));
            wire = glm::scale(wire, glm::vec3(0.02f, 3.0f, 0.02f));
            pbrShader.setMat4("model", wire);
            glDrawArrays(GL_TRIANGLES, 0, 36);
        }

        glBindVertexArray(0);

         // --- GAMBAR MEJA KONTROL FUTURISTIK ---
        glm::mat4 deskModel = glm::mat4(1.0f);
        deskModel = glm::translate(deskModel, glm::vec3(0.0f, 0.02f, 1.0f)); 
        deskModel = glm::rotate(deskModel, glm::radians(-90.0f), glm::vec3(0.0f, 1.0f, 0.0f)); 
        deskModel = glm::rotate(deskModel, glm::radians(-90.0f), glm::vec3(1.0f, 0.0f, 0.0f));
        deskModel = glm::scale(deskModel, glm::vec3(1.2f)); 

        pbrShader.setMat4("model", deskModel);
        compDesk.Draw(pbrShader);

        // Tembok
        pbrShader.use();
        // Nyalakan saklar PBR (Baca dari tekstur)
        pbrShader.setBool("usePBRMaps", true);
        pbrShader.setFloat("uvScale", 5.0f);
        pbrShader.setFloat("metallic", 0.0f); // Tembok bukan logam

        // Slot 0: Warna
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, wallTexture);
        pbrShader.setInt("texture_diffuse1", 0);

        // Slot 1: Normal
        glActiveTexture(GL_TEXTURE1);
        glBindTexture(GL_TEXTURE_2D, wallNormalMap);
        pbrShader.setInt("texture_metallic1", 1);

        // Slot 2: Roughness
        glActiveTexture(GL_TEXTURE2);
        glBindTexture(GL_TEXTURE_2D, wallRoughMap);
        pbrShader.setInt("texture_roughness1", 2);

        glBindVertexArray(cubeVAO);

        // --- TEMBOK Depan (Di belakang Rak Server) ---
        glm::mat4 wallBack = glm::mat4(1.0f);
        wallBack = glm::translate(wallBack, glm::vec3(0.0f, 2.5f, -10.0f)); 
        wallBack = glm::scale(wallBack, glm::vec3(12.0f, 10.0f, 0.1f)); 
        pbrShader.setMat4("model", wallBack);
        glDrawArrays(GL_TRIANGLES, 0, 36);

        // --- TEMBOK Belakang ---
        glm::mat4 wallFront = glm::mat4(1.0f);
        wallFront = glm::translate(wallFront, glm::vec3(0.0f, 2.5f, 4.0f)); 
        wallFront = glm::scale(wallFront, glm::vec3(12.0f, 10.0f, 0.1f)); 
        pbrShader.setMat4("model", wallFront);
        glDrawArrays(GL_TRIANGLES, 0, 36);

        // --- TEMBOK KIRI ---
        glm::mat4 wallLeft = glm::mat4(1.0f);
        wallLeft = glm::translate(wallLeft, glm::vec3(-6.0f, 2.5f, -3.0f));
        wallLeft = glm::scale(wallLeft, glm::vec3(0.1f, 10.0f, 14.0f));
        pbrShader.setMat4("model", wallLeft);
        glDrawArrays(GL_TRIANGLES, 0, 36);

        // --- TEMBOK KANAN ---
        glm::mat4 wallRight = glm::mat4(1.0f);
        wallRight = glm::translate(wallRight, glm::vec3(6.0f, 2.5f, -3.0f));
        wallRight = glm::scale(wallRight, glm::vec3(0.1f, 10.0f, 14.0f));
        pbrShader.setMat4("model", wallRight);
        glDrawArrays(GL_TRIANGLES, 0, 36);

        // --- GAMBAR DERETAN RAK SERVER (KIRI & KANAN) ---
        pbrShader.setBool("usePBRMaps", false);
        pbrShader.setFloat("uvScale", 1.0f);

        glActiveTexture(GL_TEXTURE2);
        glBindTexture(GL_TEXTURE_2D, 0);
        glActiveTexture(GL_TEXTURE1);
        glBindTexture(GL_TEXTURE_2D, 0);
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, 0);

        // RENDER ATAP (CEILING)
        // 1. Pasang tekstur tembok untuk atap
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, wallColorTex); 
        pbrShader.setInt("texture_diffuse1", 0);

        // 2. Buat matriks untuk atap
        glm::mat4 ceilingModel = glm::mat4(1.0f);
        
        ceilingModel = glm::translate(ceilingModel, glm::vec3(0.0f, 5.0f, -3.0f)); 
        
        ceilingModel = glm::scale(ceilingModel, glm::vec3(13.0f, 0.1f, 15.0f)); 
        
        pbrShader.setMat4("model", ceilingModel);

        glBindVertexArray(cubeVAO);
        glDrawArrays(GL_TRIANGLES, 0, 36);
        
        // RENDER LAYAR MONITOR 3D (HINT)
        pbrShader.use();
        
        // Pastikan PBR map dan UV Scale kembali normal
        pbrShader.setBool("usePBRMaps", false);
        pbrShader.setFloat("uvScale", 1.0f);

        pbrShader.setFloat("emissionStrength", 3.0f);

        // Pasang tekstur gambar tulisan Anda
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, hintTex);
        pbrShader.setInt("texture_diffuse1", 0);

        // Buat material layar (tidak memantulkan cahaya berlebih)
        pbrShader.setFloat("metallic", 0.0f);
        pbrShader.setFloat("roughness", 0.8f);

        // Atur Posisi dan Skala Papan Layar
        glm::mat4 screenModel = glm::mat4(1.0f);
        
        screenModel = glm::translate(screenModel, glm::vec3(0.0f, 1.33f, 0.65f)); 
        screenModel = glm::rotate(screenModel, glm::radians(0.0f), glm::vec3(0.0f, 1.0f, 0.0f)); 
        screenModel = glm::scale(screenModel, glm::vec3(1.7f, 0.75f, 0.01f)); 

        pbrShader.setMat4("model", screenModel);

        // Gambar papan layarnya
        glBindVertexArray(cubeVAO);
        glDrawArrays(GL_TRIANGLES, 0, 36);
        
        // Cleanup tekstur
        glBindTexture(GL_TEXTURE_2D, 0);

        pbrShader.setFloat("emissionStrength", 0.0f);

        // RENDER TABUNG GAS (GLTF)

        pbrShader.setBool("usePBRMaps", true); 

        glm::vec3 positions[] = {
            glm::vec3(-4.6f, 1.4f, -9.6f),
            glm::vec3(-5.6f, 1.4f, -9.3f),
            glm::vec3(-5.0f, 1.4f, -8.8f)
        };

        for (unsigned int i = 0; i < 3; i++) {
            glm::mat4 model = glm::mat4(1.0f);
            model = glm::translate(model, positions[i]);
            model = glm::rotate(model, glm::radians(-90.0f), glm::vec3(1.0f, 0.0f, 0.0f));
            model = glm::rotate(model, glm::radians(i * 45.0f), glm::vec3(0.0f, 0.0f, 1.0f));
            // CATATAN: Jika tabung tidak terlihat, coba naikkan skala (misal 10.0f) 
            // atau turunkan (misal 0.01f) tergantung ukuran asli modelnya.
            model = glm::scale(model, glm::vec3(0.3f, 0.3f, 0.6f)); 
            
            pbrShader.setMat4("model", model);
            gasCylinder.Draw(pbrShader);
        }

        // 3. Reset State agar tidak bocor ke objek lain
        pbrShader.setFloat("uvScale", 1.0f);

        pbrShader.setBool("usePBRMaps", false); 
        
        glActiveTexture(GL_TEXTURE0); glBindTexture(GL_TEXTURE_2D, 0); 
        glActiveTexture(GL_TEXTURE1); glBindTexture(GL_TEXTURE_2D, 0);
        glActiveTexture(GL_TEXTURE2); glBindTexture(GL_TEXTURE_2D, 0);

       float windowZPositions[] = { 0.0f, -3.0f, -6.0f };

        for(int i = 0; i < 3; i++) 
        {
            float zOffset = windowZPositions[i]; // Ambil nilai Z dari array


            // 1. RENDER PANEL KACA (TINTED LAB GLASS)
            pbrShader.setBool("usePBRMaps", false); 

            glActiveTexture(GL_TEXTURE0); glBindTexture(GL_TEXTURE_2D, 0); 
            glActiveTexture(GL_TEXTURE1); glBindTexture(GL_TEXTURE_2D, 0); 
            glActiveTexture(GL_TEXTURE2); glBindTexture(GL_TEXTURE_2D, 0); 

            pbrShader.setVec3("albedo", glm::vec3(0.01f, 0.04f, 0.05f)); 
            pbrShader.setFloat("metallic", 0.7f);   
            pbrShader.setFloat("roughness", 0.15f); 

            glm::mat4 glassModel = glm::mat4(1.0f);
            // Masukkan variabel zOffset di sini
            glassModel = glm::translate(glassModel, glm::vec3(5.9f, 2.0f, zOffset)); 
            glassModel = glm::scale(glassModel, glm::vec3(0.01f, 1.5f, 3.0f)); 
            pbrShader.setMat4("model", glassModel);
            
            glBindVertexArray(cubeVAO);
            glDrawArrays(GL_TRIANGLES, 0, 36);

            // 2. RENDER FRAME BINGKAI LOGAM (PINJAM TEKSTUR TEMBOK)-----
            pbrShader.setBool("usePBRMaps", true); 
            glActiveTexture(GL_TEXTURE0);
            glBindTexture(GL_TEXTURE_2D, wallTexture); // Tembok putih disulap jadi besi
            pbrShader.setInt("texture_diffuse1", 0);
            
            glActiveTexture(GL_TEXTURE1); glBindTexture(GL_TEXTURE_2D, 0); 
            glActiveTexture(GL_TEXTURE2); glBindTexture(GL_TEXTURE_2D, 0); 

            pbrShader.setFloat("metallic", 1.0f);   
            pbrShader.setFloat("roughness", 0.4f);  

            // Frame Atas (Gunakan zOffset)
            glm::mat4 frameTop = glm::mat4(1.0f);
            frameTop = glm::translate(frameTop, glm::vec3(5.88f, 2.75f, zOffset)); 
            frameTop = glm::scale(frameTop, glm::vec3(0.06f, 0.1f, 3.2f)); 
            pbrShader.setMat4("model", frameTop);
            glDrawArrays(GL_TRIANGLES, 0, 36);

            // Frame Bawah (Gunakan zOffset)
            glm::mat4 frameBottom = glm::mat4(1.0f);
            frameBottom = glm::translate(frameBottom, glm::vec3(5.88f, 1.25f, zOffset)); 
            frameBottom = glm::scale(frameBottom, glm::vec3(0.06f, 0.1f, 3.2f)); 
            pbrShader.setMat4("model", frameBottom);
            glDrawArrays(GL_TRIANGLES, 0, 36);

            // Frame Kiri (zOffset dikurang setengah lebar kaca)
            glm::mat4 frameLeft = glm::mat4(1.0f);
            frameLeft = glm::translate(frameLeft, glm::vec3(5.88f, 2.0f, zOffset - 1.55f)); 
            frameLeft = glm::scale(frameLeft, glm::vec3(0.06f, 1.55f, 0.1f)); 
            pbrShader.setMat4("model", frameLeft);
            glDrawArrays(GL_TRIANGLES, 0, 36);

            // Frame Kanan (zOffset ditambah setengah lebar kaca)
            glm::mat4 frameRight = glm::mat4(1.0f);
            frameRight = glm::translate(frameRight, glm::vec3(5.88f, 2.0f, zOffset + 1.55f)); 
            frameRight = glm::scale(frameRight, glm::vec3(0.06f, 1.55f, 0.1f)); 
            pbrShader.setMat4("model", frameRight);
            glDrawArrays(GL_TRIANGLES, 0, 36);
        }


        // RESET STATE
        pbrShader.setBool("usePBRMaps", true); 
        pbrShader.setFloat("metallic", 0.0f);
        pbrShader.setFloat("roughness", 0.5f);

        // RENDER ASET 3D WHITEBOARD
        pbrShader.setBool("usePBRMaps", true); 
        pbrShader.setFloat("uvScale", 1.0f);

        glm::mat4 whiteboardMatrix = glm::mat4(1.0f);
        
        whiteboardMatrix = glm::translate(whiteboardMatrix, glm::vec3(-5.5f, -0.05f, 0.0f));
        whiteboardMatrix = glm::rotate(whiteboardMatrix, glm::radians(180.0f), glm::vec3(0.0f, 1.0f, 0.0f));
        whiteboardMatrix = glm::scale(whiteboardMatrix, glm::vec3(0.15f, 0.15f, 0.15f)); 

        pbrShader.setMat4("model", whiteboardMatrix);
        whiteboardAsset.Draw(pbrShader);
        
        // Reset state
        pbrShader.setFloat("uvScale", 1.0f);

        // Pintu
        pbrShader.setBool("usePBRMaps", true); 
        pbrShader.setFloat("metallic", 0.0f);
        pbrShader.setFloat("roughness", 0.5f);

        pbrShader.setBool("usePBRMaps", true); 
        pbrShader.setFloat("uvScale", 1.0f);

        glm::mat4 pintuLab = glm::mat4(1.0f);
        
        pintuLab = glm::translate(pintuLab, glm::vec3(4.5f, 1.4f, 3.9f));
        pintuLab = glm::rotate(pintuLab, glm::radians(180.0f), glm::vec3(0.0f, 1.0f, 0.0f));
        pintuLab = glm::scale(pintuLab, glm::vec3(1.4f, 1.4f, 1.4f)); 

        pbrShader.setMat4("model", pintuLab);
        labDoor.Draw(pbrShader);
        
        // Reset state
        pbrShader.setFloat("uvScale", 1.0f);

        // BIKIN BLOB SHADOW (BAYANGAN PALSU BAWAH WHITEBOARD)
        pbrShader.setBool("usePBRMaps", false);
        glActiveTexture(GL_TEXTURE0); glBindTexture(GL_TEXTURE_2D, 0); 
        
        // 2. Setting Material Bayangan
        pbrShader.setVec3("albedo", glm::vec3(0.01f, 0.01f, 0.01f)); 
        pbrShader.setFloat("metallic", 0.0f);   // Bayangan tidak memantul
        pbrShader.setFloat("roughness", 1.0f);  // Bayangan sangat kasar (tidak mengkilap)

        glm::mat4 shadowModel = glm::mat4(1.0f);
        
        shadowModel = glm::translate(shadowModel, glm::vec3(-5.5f, 0.01f, 0.0f));
        shadowModel = glm::rotate(shadowModel, glm::radians(90.0f), glm::vec3(0.0f, 1.0f, 0.0f));
        shadowModel = glm::scale(shadowModel, glm::vec3(1.8f, 0.001f, 0.4f)); 
        
        pbrShader.setMat4("model", shadowModel);
        
        // Gambar kubus pipihnya
        glBindVertexArray(cubeVAO);
        glDrawArrays(GL_TRIANGLES, 0, 36);
        
        // Reset State
        pbrShader.setBool("usePBRMaps", true);

        if (glfwGetKey(window, GLFW_KEY_I) == GLFW_PRESS) {
            tampilkanInfo = true;
        }

        if (tampilkanInfo) {

            ImGui::SetNextWindowPos(ImVec2(10, SCR_HEIGHT - 210), ImGuiCond_Always);
            ImGui::SetNextWindowSize(ImVec2(SCR_WIDTH - 20, 200), ImGuiCond_Always);

            // Tambahan Flag: NoScrollbar agar UI tetap bersih jika teksnya pas
            ImGuiWindowFlags window_flags = ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoMove | 
                                            ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoScrollbar;
                                            
            ImGui::Begin("TERMINAL - QUANTUM DATABASE", &tampilkanInfo, window_flags); 
            
            // Header Terminal
            ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.0f, 1.0f, 0.0f, 1.0f));
            ImGui::Text(">> SYSTEM_READY: MENGAKSES ARSIP DATA KUANTUM...");
            ImGui::PopStyleColor();
            ImGui::Separator();
            ImGui::Columns(2, "DataColumns", true); 

            // KOLOM 1: SEJARAH (Ringkas)
            ImGui::TextColored(ImVec4(0.0f, 0.8f, 1.0f, 1.0f), "[ SEJARAH SINGKAT ]");
            ImGui::TextWrapped("- 1980-an: Konsep diajukan oleh fisikawan Richard Feynman.");
            ImGui::TextWrapped("- 1994: Algoritma Shor membuktikan komputer kuantum dapat meretas enkripsi internet klasik.");
            ImGui::TextWrapped("- 2019: Google capai 'Supremasi Kuantum' (Mesin Sycamore), selesaikan hitungan 10.000 tahun dalam 200 detik.");
            
            ImGui::NextColumn();
            
            // KOLOM 2: KEGUNAAN (Ringkas)
            ImGui::TextColored(ImVec4(0.0f, 0.8f, 1.0f, 1.0f), "[ APLIKASI & KEGUNAAN ]");
            ImGui::TextWrapped("- Medis: Simulasi molekul instan untuk temukan obat/vaksin.");
            ImGui::TextWrapped("- Logistik: Optimasi rute kargo & prediksi pasar saham.");
            ImGui::TextWrapped("- Keamanan: Kriptografi masa depan yang secara hukum fisika mustahil disadap.");

            // Kembali ke 1 Kolom
            ImGui::Columns(1); 
            
            ImGui::Separator();
            ImGui::Spacing();

            ImGui::TextColored(ImVec4(0.5f, 0.5f, 0.5f, 1.0f), ">> Tekan tombol [X] pada keyboard untuk menutup terminal.");
            if (glfwGetKey(window, GLFW_KEY_X) == GLFW_PRESS) {
                tampilkanInfo = false;
            }
            ImGui::End();
        }
        // Render perintah ImGui ke layar
        ImGui::Render();
        ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());

        // Tukar buffer dan periksa event
        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    // --- CLEANUP IMGUI ---
    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplGlfw_Shutdown();
    ImGui::DestroyContext();
    // Bersihkan resource saat keluar
    glfwTerminate();
    return 0;
}

// --- FUNGSI-FUNGSI PENDUKUNG ---
void processInput(GLFWwindow *window)
{
    if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS)
        glfwSetWindowShouldClose(window, true);

    if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS)
        camera.ProcessKeyboard(FORWARD, deltaTime);
    if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS)
        camera.ProcessKeyboard(BACKWARD, deltaTime);
    if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS)
        camera.ProcessKeyboard(LEFT, deltaTime);
    if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS)
        camera.ProcessKeyboard(RIGHT, deltaTime);
}

// Saat window diubah ukurannya oleh pengguna
void framebuffer_size_callback(GLFWwindow* window, int width, int height)
{
    glViewport(0, 0, width, height);
}

// Saat mouse digerakkan (Mengarahkan kamera)
void mouse_callback(GLFWwindow* window, double xposIn, double yposIn)
{
    float xpos = static_cast<float>(xposIn);
    float ypos = static_cast<float>(yposIn);

    if (firstMouse)
    {
        lastX = xpos;
        lastY = ypos;
        firstMouse = false;
    }

    float xoffset = xpos - lastX;
    float yoffset = lastY - ypos; // Dibalik karena koordinat y dari bawah ke atas

    lastX = xpos;
    lastY = ypos;

    camera.ProcessMouseMovement(xoffset, yoffset);
}

// Saat roda mouse diputar (Zoom in/out)
void scroll_callback(GLFWwindow* window, double xoffset, double yoffset)
{
    camera.ProcessMouseScroll(static_cast<float>(yoffset));
}