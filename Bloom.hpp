#pragma once
#include "Shader.hpp"


#define BLOOM_INTENSITY 0.9f

namespace gps {
    class Bloom {
    public:
        void init();
        void draw(int width, int height, float intensity);
        void cleanup();

    private:
        Shader shader;
        GLuint vao = 0;
        GLuint scene = 0;
        int width = 0;
        int height = 0;
    };
}
