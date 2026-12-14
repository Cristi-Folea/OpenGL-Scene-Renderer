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
| `main.cpp` | `SCENE_SCALE`, `LIFT_SECONDS`, `TRANSITION_SECONDS`, `SHADOW_WIDTH`, `SHADOW_HEIGHT`, `POINT_SHADOW_SIZE` |
| `Camera.hpp` | `INITIAL_CAMERA_SPEED`, `MOUSE_SENSITIVITY`, `CAMERA_INERTIA`, `INITIAL_FOV`, `FAR_PLANE` |
| `Mesh.hpp` | `ALPHA_CUTOFF` |
| `Bloom.hpp` | `BLOOM_INTENSITY` |
| `shaders/bloom.frag` | `BLOOM_LOD`, `BLOOM_THRESHOLD` |
| `shaders/shaderStart.frag` | `FOG_DENSITY`, `FOG_START`, `HEADLIGHT_RANGE`, `HEADLIGHT_COLOR`, `UFO_RANGE`, `UFO_COLOR`, `UFO_POWER`, `BEAM_POWER` |
| `shaders/beam.frag` | `BEAM_COLOR` |

Dup? modificarea unei set?ri C++, recompileaz? proiectul. Pentru modific?ri GLSL, reporne?te aplica?ia.

## Iarba procedurală și vântul

În [Model3D.cpp](Model3D.cpp), `generateGrass()` distribuie rădăcinile pe triunghiurile terenului la pornire. Numărul de fire depinde de aria proiectată pe planul XZ și de `GRASS_DENSITY` din [main.cpp](main.cpp). Pentru fiecare rădăcină păstrăm poziția, normala terenului și două numere aleatoare în `vTexCoords`.

### Cum construim un fir de iarbă (blade of grass)

În [Mesh.cpp](Mesh.cpp), `glDrawArraysInstanced(GL_TRIANGLES, 0, 3, ...)` desenează câte un triunghi pentru fiecare rădăcină. Prin `glVertexAttribDivisor(i, 1)`, cele trei vârfuri ale unui fir primesc aceleași date. În [shaderStart.vert](shaders/shaderStart.vert), `gl_VertexID` le diferențiază.

```glsl
bool tip = gl_VertexID == 2;
float width = gl_VertexID == 0 ? -0.12 : 0.12;
```

| `gl_VertexID` | `tip` | Poziție față de rădăcină |
|---|---|---|
| 0 | fals | Un capăt al bazei, la `-0.12 * dir` |
| 1 | fals | Celălalt capăt, la `+0.12 * dir` |
| 2 | adevărat | Vârful mobil. Aici ignorăm `width`. |

`width` este deplasarea cu semn față de centru. Baza are lățimea totală **0,24** și intră cu 0,06 unități în sol. Orientarea sa în planul XZ este `dir = vec2(cos(angle), sin(angle))`, unde `angle = uv.x * 2π`. Fiecare fir primește astfel o orientare stabilă.

În repaus, înălțimea este `0.55 + 0.65 * uv.y`, între 0,55 și 1,20 unități. Vârful se înclină cu 0,22 unități perpendicular pe bază, în direcția `vec2(-dir.y, dir.x)`. La final, shaderul setează `uv.x` la 0 pentru bază și la 1 pentru vârf. [Shaderul de fragment](shaders/shaderStart.frag) folosește valoarea interpolată pentru a trece de la verde închis la verde deschis.

### Cum se formează vârtejurile

Doar vârful se mișcă. Două centre se deplasează pe teren în funcție de timpul în secunde. Pentru fiecare centru, `vortex()` rotește cu 90° vectorul de la centru la rădăcină. Astfel, firele se apleacă de-a lungul unui cerc. Semnele opuse ale lui `spin` dau sensuri de rotație opuse.

Vântul crește treptat din centrul vârtejului, atinge maximul între razele 7 și 9 și dispare la raza 38. O undă sinusoidală mai slabă mișcă iarba și în afara vârtejurilor. Prin normalizare păstrăm distanța dintre rădăcină și vârf, astfel încât firul se apleacă fără să se alungească.

## Controale

| Control | Acțiune |
|---|---|
| Enter | Pornește sau oprește turul de 27,5 secunde. La 5,5 s începe trecerea la noapte lângă dube. La 16,5 s camera urmărește ridicarea vacii spre OZN. |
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

Implementarea adaptează Lab9 la patru cascade. În prima etapă, `computeLightSpaceTrMatrix` calculează matricea fiecărei cascade, iar `RenderTheScene` desenează obiectele cu `depthMapShader` în `shadowMapFBO`. Fiecare strat din `depthMapTexture` stochează adâncimile unei cascade.

În etapa de randare din perspectiva camerei, `shaderStart.vert` calculează `fragPosLightSpace` pentru fiecare cascadă. În `shaderStart.frag`, `computeShadow()` compară `currentDepth` cu `closestDepth` din stratul selectat. Umbra atenuează componentele difuză și speculară ale luminii direcționale.

Camera împarte scena în patru intervale de adâncime, cu limite la 15, 60, 250 și 1000 de unități. Pentru fiecare interval, scena este randată din direcția luminii într-un strat al unei texturi de adâncime de 2048 × 2048.

Shaderul selectează o singură cascadă în funcție de adâncimea fragmentului în spațiul camerei. Pentru lumina direcțională, corecția de adâncime depinde de înclinarea suprafeței și de rezoluția texturii. Pentru faruri și OZN, corecția este fixă, de 0,2 unități OBJ.

Ceața pe obiecte crește liniar cu distanța de la cameră după pragul `FOG_START`. Parametrul `FOG_DENSITY` controlează cât de repede crește intensitatea ceții.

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
