//
// Created by crist on 12/4/2026.
//

#ifndef PROIECT_OPENGL_GRASS_H
#define PROIECT_OPENGL_GRASS_H
#include "Model3D.hpp"


class Grass {

#define GRASS_DENSITY 0.5f


public:

    Grass(gps::Model3D *model3D);
    ~Grass();

    void computeVertices();



private:

    gps::Model3D *referenceModel;

    struct Clump {
        glm::vec3 position;
        glm::vec3 normal;
        float rotation;
        float scale;
        float seed;
    };

    std::vector<Clump> clumps;


};


#endif //PROIECT_OPENGL_GRASS_H
