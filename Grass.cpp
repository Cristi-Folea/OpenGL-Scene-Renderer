//
// Created by crist on 12/4/2026.
//

#include "Grass.h"

Grass::Grass(gps::Model3D *model3D) {
    referenceModel = model3D;
}

Grass::~Grass() {
    referenceModel = nullptr;
}

void Grass::computeVertices() {

    const std::vector<gps::Mesh>&modelReferenceMeshes = *referenceModel->getMeshes();
    clumps.clear();

    for (const gps::Mesh& mesh : modelReferenceMeshes) {

        for (size_t index = 0; index + 2 < mesh.indices.size(); index+=3) {

            GLuint m,n,p;
            m = mesh.indices[index];
            n = mesh.indices[index+1];
            p = mesh.indices[index+2];

            const gps::Vertex &v1 = mesh.vertices[m];
            const gps::Vertex &v2 = mesh.vertices[n];
            const gps::Vertex &v3 = mesh.vertices[p];

            auto edge1 = v2.Position - v1.Position;
            auto edge2 = v3.Position - v1.Position;

            float area = 0.5f * glm::length(glm::cross(edge1, edge2));

            auto expectedClumpCount = (int)(area * GRASS_DENSITY);

            for ( int clump_index = 0; clump_index < expectedClumpCount; clump_index++) {

                auto r1 = ((float) rand() / (RAND_MAX));
                auto r2 = ((float) rand() / (RAND_MAX));

                auto s = (float)sqrt(r1);
                auto w1 = 1 - s;
                auto w2 = s * (1 - r2);
                auto w3 = s * r2;

                glm::vec3 position = w1 * v1.Position + w2 * v2.Position + w3 * v3.Position;
                glm::vec3 normal = glm::normalize(w1 * v1.Normal + w2 * v2.Normal + w3 * v3.Normal);

                Clump clump{position,normal,0,0,0};

                clumps.push_back(clump);
            }
        }
    }

}
