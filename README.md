a# OpenGL Scene Renderer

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
- Două cubemap-uri încărcate din imagini PNG, cu nori ziua și stele noaptea.
- Soare și lună procedurale, apus, răsărit și umbre sincronizate cu lumina activă.
- Faruri, stopuri și iluminare la restaurant, cu efect de bloom noaptea.
- Randare solidă cu normale interpolate (smooth) sau cu o normală pe triunghi (flat) și mod wireframe.
- Rotirea modelului și a luminii cu ajutorul tastaturii.

## Unde modific setările

| Fișier | Exemple de setări |
|---|---|
| `Bloom.hpp` | `BLOOM_INTENSITY`, `BLOOM_START`, `BLOOM_FULL` |
| `Camera.hpp` | Viteza, sensibilitatea, câmpul vizual și limitele de vizibilitate |
| `Skybox.hpp` | Numărul de fețe și unitățile de textură pentru zi și noapte |
| `Mesh.hpp` | Materialele implicite, pragul de transparență și formatul vertecșilor |
| `main.cpp` | Fereastra, transformările scenei, umbrele, tranziția zi/noapte și culorile luminii și ceții |
| `shaders/bloom.frag` | Nivelul de estompare și pragul de luminozitate |
| `shaders/skybox.frag` | Culoarea apusului, dimensiunea și strălucirea soarelui și a lunii |
| `shaders/shaderStart.frag` | Farurile, restaurantul, filtrarea PCF, bias-ul și culorile cascadelor |

După modificarea unei setări C++, recompilează proiectul. Pentru modificări GLSL, repornește aplicația. Păstrează sincronizate `CASCADE_COUNT` și locațiile atributelor de vertex între C++ și GLSL.

## Controale

| Control | Acțiune |
|---|---|
| Mouse | Rotirea camerei |
| W / A / S / D | Deplasarea camerei |
| Space / Left Ctrl | Deplasare în sus / jos |
| Left Shift | Mărirea vitezei camerei |
| Rotița mouse-ului | Zoom in / out |
| Q / E | Rotirea mașinii |
| T | Tranziție zi/noapte în 5 secunde. O nouă apăsare inversează tranziția. |
| J / L | Rotirea soarelui și a lunii în jurul scenei |
| I | Solid (smooth) → wireframe → poligonal (flat) → solid (smooth) |
| M | Activează sau dezactivează culorile cascadelor (roșu, verde, albastru și galben, de aproape spre departe) |
| Esc | Închiderea aplicației |

## Cerul și iluminarea

Fiecare dubă are două faruri punctiforme. Lumina se atenuează cu distanța, iar caroseria blochează lumina prin umbre.

O sursă punctiformă aflată sub OZN urmărește mișcarea navei și luminează în toate direcțiile. Lumina se atenuează cu distanța și devine mai intensă când se activează fasciculul cu tasta B.

Soarele și luna se află în direcții opuse. Din poziția inițială, ridică privirea pentru a vedea luna noaptea. Ziua, întoarce-te în direcția opusă pentru a vedea soarele. Poți folosi și tastele J / L pentru a roti cerul luminos față de cameră.

`Skybox.cpp` încarcă șase imagini pentru fiecare cubemap din `textures/skybox/day` și `textures/skybox/night`. Un singur triunghi acoperă ecranul. Direcția de privire depinde de rotația camerei și de proiecție, astfel încât deplasarea camerei păstrează cerul la aceeași distanță.

`skybox.vert` trimite direcția către fragment shader și pune cerul la adâncimea maximă. `skybox.frag` combină cele două texturi cu `mix`. Produsul scalar dintre direcția de privire și direcția soarelui se apropie de 1 când privim spre soare. Pentru lună folosim direcția opusă.

Lumina direcțională folosește umbre în cascade. Farurile și OZN-ul folosesc câte un cubemap de adâncime. Hărțile farurilor se calculează la pornire, iar cele șase fețe ale cubemap-ului OZN-ului se actualizează la fiecare cadru.

Pentru bloom, `fullscreen.vert` desenează un dreptunghi din două triunghiuri pe tot ecranul. Efectul se dezactivează în modurile wireframe și de vizualizare a cascadelor.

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
