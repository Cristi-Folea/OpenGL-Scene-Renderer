# Notite

Tabel ce e de facut:

| Status | Obiectiv | Notite |
| ------ | -------- | ------ |
 | Implementare camera | X | Trebuie sa se miste, dupa facut o animatie |


## Pipelineul OpenGL:

![img.png](img.png)
> ***Trebuie*** implementat <span style="color:red"> Vertex Shader</span> si <span style="color:red"> Fragment Shader</span>.



## Models 3D:
```c++
gps::Model3D model3d
```
Este modelul 3D importat.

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


# TODO:
In Model3D, materialul este citit in currentMaterial dar
nu este pasat nicaieri mai departe.

Ca sa fie folosit *currentMaterial*, trebuie pastrat in Mesh, trimis ca
uniform la desenare si preluat de shader.