#pragma once
#include "Shader.hpp"

// Bloom: intervalul de activare foloseste nightFactor.
#define BLOOM_INTENSITY 0.7f
#define BLOOM_START 0.45f
#define BLOOM_FULL 0.85f
#define BLOOM_DOWNSAMPLE 2
#define BLOOM_TEXTURE_UNIT 0
#define FULLSCREEN_VERTEX_COUNT 4

namespace gps {
    class Bloom {
    public:
        void init();
        void draw(int width, int height, float intensity);
        void cleanup();

    private:
        Shader shader;
        GLuint vao = 0;
        GLuint framebuffer = 0;
        GLuint scene = 0;
        GLuint highlights = 0;
        int width = 0;
        int height = 0;
        void resize(int w, int h);
    };
}
