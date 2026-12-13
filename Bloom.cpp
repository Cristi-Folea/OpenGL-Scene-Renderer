#include "Bloom.hpp"

namespace gps {
    void Bloom::init() {
        shader.loadShader("../shaders/fullscreen.vert", "../shaders/bloom.frag");
        shader.useShaderProgram();
        shader.setInt("image", BLOOM_TEXTURE_UNIT);
        glGenVertexArrays(1, &vao);
        glGenTextures(1, &scene);
        glActiveTexture(GL_TEXTURE0 + BLOOM_TEXTURE_UNIT);
        glBindTexture(GL_TEXTURE_2D, scene);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    }

    void Bloom::draw(int w, int h, float intensity) {
        if (intensity <= 0.0f || w <= 0 || h <= 0) return;

        glActiveTexture(GL_TEXTURE0 + BLOOM_TEXTURE_UNIT);
        glBindTexture(GL_TEXTURE_2D, scene);
        if (w != width || h != height) {
            glTexImage2D(GL_TEXTURE_2D, 0, GL_SRGB8_ALPHA8, w, h, 0, GL_RGBA, GL_UNSIGNED_BYTE, nullptr);
            width = w;
            height = h;
        }
        glCopyTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, 0, 0, w, h);
        glGenerateMipmap(GL_TEXTURE_2D);

        glDisable(GL_DEPTH_TEST);
        glBindVertexArray(vao);
        shader.useShaderProgram();
        shader.setFloat("intensity", intensity);
        glEnable(GL_BLEND);
        glBlendFunc(GL_ONE, GL_ONE);
        glDrawArrays(GL_TRIANGLE_STRIP, 0, FULLSCREEN_VERTEX_COUNT);
        glDisable(GL_BLEND);
        glBindVertexArray(0);
        glEnable(GL_DEPTH_TEST);
    }

    void Bloom::cleanup() {
        glDeleteTextures(1, &scene);
        glDeleteVertexArrays(1, &vao);
        shader.cleanup();
    }
}
