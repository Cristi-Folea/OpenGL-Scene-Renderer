# OpenGL Scene Renderer

Renderer 3D interactiv realizat în C++ și OpenGL. Proiectul încarcă modele 3D în format OBJ, aplică texturi și iluminare Blinn–Phong, generează umbre prin shadow mapping și permite explorarea scenei cu mouse-ul și tastatura.

## Scena

Scena curentă conține modelul Nanosuit, un plan pentru sol și un cub alb care indică poziția luminii. Modelele sunt încărcate din fișiere OBJ, împreună cu materialele MTL și texturile disponibile.

## Funcționalități implementate

- Cameră FPS controlată din mouse și tastatură, cu inerție la deplasare.
- Zoom cu rotița mouse-ului, prin ajustarea câmpului vizual.
- Iluminare Blinn–Phong: componente ambientale, diffuse și speculare.
- Texturi diffuse și speculare, acolo unde sunt disponibile.
- Shadow mapping cu depth map generată într-un framebuffer.
- Afișarea depth map-ului pentru depanare.
- Comutare între randarea solidă și wireframe.
- Rotirea modelului și a luminii cu ajutorul tastaturii.

## Controale

| Control | Acțiune |
|---|---|
| Mouse | Rotirea camerei |
| W / A / S / D | Deplasarea camerei |
| Space / Left Ctrl | Deplasare în sus / jos |
| Left Shift | Mărirea vitezei camerei |
| Rotița mouse-ului | Zoom in / out |
| Q / E | Rotirea modelului Nanosuit |
| J / L | Rotirea luminii |
| I | Comutare solid / wireframe |
| M | Afișarea sau ascunderea depth map-ului |
| Esc | Închiderea aplicației |

## Cum funcționează randarea umbrelor

La fiecare cadru, scena este desenată mai întâi din perspectiva luminii într-un framebuffer dedicat. Adâncimea rezultată este salvată într-o textură. În etapa de randare normală, fragment shader-ul compară adâncimea fragmentului cu depth map-ul pentru a determina dacă acesta este umbrit.

Tasta `M` afișează depth map-ul pe un quad pe tot ecranul. Acesta este doar un mod de depanare, nu o altă randare a scenei.

## Organizarea proiectului

- `main.cpp` — inițializarea OpenGL, input-ul, framebuffer-ul pentru umbre și bucla principală de randare.
- `Camera.hpp`, `Camera.cpp` — poziția, orientarea, mișcarea și inerția camerei.
- `Model3D.hpp`, `Model3D.cpp` — încărcarea modelelor OBJ, a materialelor și a texturilor.
- `Mesh.hpp`, `Mesh.cpp` — datele mesh-urilor și trimiterea lor către OpenGL.
- `Shader.hpp`, `Shader.cpp` — încărcarea, compilarea și folosirea shader-elor.
- `shaders/` — shader-ele pentru scena principală, lumina, shadow map și afișarea depth map-ului.
- `objects/` — modelele și texturile folosite de scenă.
- `docs/` — materiale de laborator și notițe.

## Tehnologii și dependențe

- C++20
- OpenGL 4.1 Core Profile
- GLFW
- GLEW
- GLM
- tinyobjloader și stb_image, incluse în proiect

## Build și rulare

Proiectul folosește CMake și așteaptă ca pachetele GLM, GLFW și GLEW să fie disponibile în configurația CMake.
