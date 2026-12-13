# OpenGL Scene Renderer

Renderer 3D interactiv realizat în C++ și OpenGL. Proiectul încarcă modele 3D în format OBJ, aplică texturi și iluminare Blinn–Phong, generează umbre prin shadow mapping și permite explorarea scenei cu mouse-ul și tastatura.

## Scena

Scena conține un Mercedes-Benz, terenul, șoseaua și restaurantul. Modelele sunt încărcate din fișiere OBJ, împreună cu materialele MTL și texturile disponibile.

## Funcționalități implementate

- Cameră FPS controlată din mouse și tastatură, cu inerție la deplasare.
- Zoom cu rotița mouse-ului, prin ajustarea câmpului vizual.
- Iluminare Blinn–Phong: componente ambientale, diffuse și speculare.
- Texturi diffuse și speculare, acolo unde sunt disponibile.
- Shadow mapping cu depth map generată într-un framebuffer.
- Vizualizarea celor patru cascade prin culori distincte.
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
| Q / E | Rotirea mașinii |
| J / L | Rotirea luminii |
| I | Comutare solid / wireframe |
| M | Activează sau dezactivează culorile cascadelor (roșu, verde, albastru și galben, de aproape spre departe) |
| Esc | Închiderea aplicației |

## Cum funcționează randarea umbrelor

Camera împarte scena în patru intervale de adâncime, cu limite la 15, 60, 250 și 1000 de unități. Pentru fiecare interval, scena este randată din direcția luminii într-un strat al unei texturi de adâncime de 2048 × 2048. Proiecția fiecărei cascade urmărește camera în pași de un texel pentru a reduce tremurul umbrelor.

Fragment shader-ul alege cascada după adâncimea în spațiul camerei. Filtrarea PCF folosește 3 × 3 eșantioane, iar corecția de adâncime depinde de înclinarea suprafeței. În ultimele 10% din distanța până la fiecare limită interioară, shader-ul combină umbrele din două cascade vecine.

## Organizarea proiectului

- `main.cpp` — inițializarea OpenGL, input-ul, framebuffer-ul pentru umbre și bucla principală de randare.
- `Camera.hpp`, `Camera.cpp` — poziția, orientarea, mișcarea și inerția camerei.
- `Model3D.hpp`, `Model3D.cpp` — încărcarea modelelor OBJ, a materialelor și a texturilor.
- `Mesh.hpp`, `Mesh.cpp` — datele mesh-urilor și trimiterea lor către OpenGL.
- `Shader.hpp`, `Shader.cpp` — încărcarea, compilarea și folosirea shader-elor.
- `shaders/` — shader-ele pentru scena principală, lumină și umbre.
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
