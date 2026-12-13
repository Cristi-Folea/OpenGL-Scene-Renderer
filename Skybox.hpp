#pragma once
#include "Shader.hpp"

#define CUBEMAP_FACE_COUNT 6
#define SKY_DAY_UNIT 0
#define SKY_NIGHT_UNIT 1

namespace gps {
    class Skybox {
    public:
        bool init();
        void draw(const glm::mat4& view, const glm::mat4& projection,
                  const glm::vec3& sunDirection, float nightFactor,
                  const glm::vec3* fogColor);
        void cleanup();

    private:
        Shader shader;
        GLuint vao = 0;
        GLuint dayMap = 0;
        GLuint nightMap = 0;
        bool loadCubemap(GLuint& texture, const std::string& folder);
    };
}
