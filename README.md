# OpenGL Scene Renderer

Renderer 3D interactiv realizat în C++ și OpenGL. Proiectul încarcă modele 3D în format OBJ, aplică texturi și iluminare Blinn–Phong, generează umbre prin shadow mapping și permite explorarea scenei cu mouse-ul și tastatura.

## Scena

Scena curentă conține modelul Nanosuit, un plan pentru sol și un cub alb care indică poziția luminii. Modelele sunt încărcate din fișiere OBJ, împreună cu materialele MTL și texturile disponibile.

## Funcționalități implementate

- Cameră FPS controlată din mouse și tastatură, cu inerție la deplasare.
- Zoom cu rotița mouse-ului, prin ajustarea câmpului vizual.
- Iluminare Blinn–Phong: componente ambientale, diffuse și speculare.
- Texturi diffuse și speculare, acolo unde sunt disponibile.
- Cascaded shadow mapping cu patru frusta de umbră și suport pentru mai multe lumini direcționale.
- Iarbă generată prin instanțiere pe suprafețele orientate în sus ale terenului într-o rază mobilă în jurul camerei, animată de vânt și inclusă în randarea umbrelor.
- Obiectele din afara frustum-ului camerei sunt excluse din randarea scenei folosind volumele lor de încadrare.
- Vizualizarea culorilor cascadelor pentru depanare.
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
| N | Comutarea nuanțelor pentru cele patru cascade de umbră |
| G | Activarea sau dezactivarea ierbii animate |
| Esc | Închiderea aplicației |

## Cum funcționează randarea umbrelor

La fiecare cadru, frustum-ul camerei este împărțit în patru cascade, cu intervale logaritmice și uniforme combinate. Bounds-urile scenei sunt incluse la calcularea frustum-ului luminii, astfel încât obiectele din afara cadrului camerei pot proiecta umbre în scenă. Zonele de tranziție între cascade se suprapun și amestecă umbrele pentru a evita rupturile la limite. Scena este desenată din perspectiva fiecărei lumini direcționale și cascade într-un layer al unei texturi de adâncime 2D array.

Tasta `M` afișează depth map-ul primei cascade pe un quad pe tot ecranul. Tasta `N` colorează scena diferit pentru fiecare interval de cascadă; ambele sunt moduri de depanare.

Iarba folosește poziții stabile într-o grilă, proiectate pe triunghiurile orientate în sus ale terenului, într-o rază de 100 de unități în jurul camerei. Patch-ul se actualizează pe măsură ce camera se deplasează, fără să schimbe pozițiile firelor care rămân în raza comună. Firele sunt animate în vertex shader, iar aceeași deformare bazată pe timp este folosită la generarea depth map-urilor, astfel încât umbrele se mișcă împreună cu ele.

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
