#  Quantum Lab Simulation
![C++](https://img.shields.io/badge/C%2B%2B-00599C?style=for-the-badge&logo=c%2B%2B&logoColor=white)
![OpenGL](https://img.shields.io/badge/OpenGL-5586A4?style=for-the-badge&logo=opengl&logoColor=white)
![GLFW](https://img.shields.io/badge/GLFW-247BA0?style=for-the-badge&logo=vulkan&logoColor=white)
![ImGui](https://img.shields.io/badge/ImGui-white?style=for-the-badge&logo=imgui&logoColor=black)

Quantum Lab Simulation adalah sebuah purwarupa lingkungan virtual 3D interaktif yang mengeksplorasi visualisasi laboratorium komputasi kuantum futuristik. Proyek ini dibangun secara native menggunakan C++ dan OpenGL API dengan fokus pada akurasi material menggunakan teknik Physically Based Rendering (PBR).
## 🚀 Fitur Unggulan

* Physically Based Rendering (PBR): Implementasi model pencahayaan Cook-Torrance BRDF untuk simulasi interaksi cahaya yang realistis pada berbagai material seperti emas, baja, dan kaca.
* Advanced Model Loading: Integrasi pustaka Assimp (Open Asset Import Library) untuk memproses data model 3D kompleks berformat .gltf atau .obj.
* Interactive Terminal (Dear ImGui): Antarmuka pengguna berbasis terminal untuk menyajikan data edukasi komputasi kuantum secara dinamis.
* First-Person Navigation & Collision: Sistem kamera FPS yang dilengkapi dengan deteksi tabrakan Axis-Aligned Bounding Box (AABB) untuk navigasi ruang yang aman.

## 🛠️ Arsitektur Teknis

Proyek ini mengimplementasikan alur kerja grafika modern:
* Vertex Shader: Menangani transformasi koordinat, kalkulasi normal matriks, dan pemetaan UV.
* Fragment Shader: Melakukan kalkulasi cahaya fisik, gamma correction, dan tone mapping.
* Memory Management: Penggunaan interleaved data pada VAO, VBO, dan EBO untuk efisiensi pengiriman data ke GPU.
* Asset Pipeline: Pengolahan tekstur (Diffuse, Normal, Roughness) menggunakan stb_image dan Anisotropic Filtering.

## 👨‍💻 Kontributor
* Farel Farizi Purnomosasi        | https://github.com/FrlFrz
* Abraham Miko Pratama            | https://github.com/Abraham-Miko
* Adhyaksa Daudi Musthofa Akhyar  | https://github.com/AdhyDa
