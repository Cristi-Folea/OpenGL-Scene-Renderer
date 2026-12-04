# Notite

#### Links:
- [learnOpenGL](https://learnopengl.com/Getting-started/Hello-Window)
- [FreeType Font Library](https://freetype.org/index.html)
- [Cubemaps](https://learnopengl.com/Advanced-OpenGL/Cubemaps)

## Ce as vrea:
1. Cascaded Shadow Mapping cu cele 4 zone randate cu tente de culoare diferite (DONE)
2. Ceata fog
3. Zoom cu rotita (DONE)
4. Sprites
5. Bloom
6. Cubemaps

### Implementat:
- Blinn Phong
- Camera
- Cascaded Shadow Mapping



## Pipelineul OpenGL:

![img.png](img.png)
> ***Trebuie*** implementat <span style="color:red"> Vertex Shader</span> si <span style="color:red"> Fragment Shader</span>.

## Mesh :
Este structura fiica in spatiul 3D a unui  obiect.
Are varfurile obiectului.

## Shader :
Este un program mic care ruleaza pe GPU si calculeaza cum trebuie desenat fiecare pixel al unui Mesh pe ecran.

Calculeaza:
- Culoare si textura
- Lumina si umbra
- Efecte vizuala (valurile apei, foc si iarba ce se misca)
  - Fara a modifica permanent Mesh-ul.


## Poate utile:
>In Model3D, materialul este citit in currentMaterial dar
nu este pasat nicaieri mai departe.
>Ca sa fie folosit *currentMaterial*, trebuie pastrat in Mesh, trimis ca
uniform la desenare si preluat de shader.

 