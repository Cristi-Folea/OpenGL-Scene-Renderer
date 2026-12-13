#include "Bloom.hpp"

namespace gps {
    void Bloom::init() {
        shader.loadShader("../shaders/fullscreen.vert", "../shaders/bloom.frag");
        shader.useShaderProgram();
        shader.setInt("image", BLOOM_TEXTURE_UNIT);
        glGenVertexArrays(1, &vao);
        glGenFramebuffers(1, &framebuffer);
        glGenTextures(1, &scene);
        glGenTextures(1, &highlights);
    }

    static void allocateTexture(GLuint id, int w, int h) {
        glBindTexture(GL_TEXTURE_2D, id);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_SRGB8_ALPHA8, w, h, 0, GL_RGBA, GL_UNSIGNED_BYTE, nullptr);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    }

    void Bloom::resize(int w, int h) {
        width = w;
        height = h;
        allocateTexture(scene, w, h);
        allocateTexture(highlights, w / BLOOM_DOWNSAMPLE, h / BLOOM_DOWNSAMPLE);
    }

    void Bloom::draw(int w, int h, float intensity) {
        if (intensity <= 0.0f || w < BLOOM_DOWNSAMPLE || h < BLOOM_DOWNSAMPLE)
            return;
        glActiveTexture(GL_TEXTURE0 + BLOOM_TEXTURE_UNIT);
        if (width != w || height != h)
            resize(w, h);

        // Resolve the multisampled scene before reading its bright pixels.
        glBindFramebuffer(GL_DRAW_FRAMEBUFFER, framebuffer);
        glFramebufferTexture2D(GL_DRAW_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, scene, 0);
        glBlitFramebuffer(0, 0, w, h, 0, 0, w, h, GL_COLOR_BUFFER_BIT, GL_NEAREST);

        glFramebufferTexture2D(GL_DRAW_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, highlights, 0);
        glDisable(GL_DEPTH_TEST);
        glBindVertexArray(vao);
        shader.useShaderProgram();
        shader.setBool("extract", true);
        glBindTexture(GL_TEXTURE_2D, scene);
        glViewport(0, 0, w / BLOOM_DOWNSAMPLE, h / BLOOM_DOWNSAMPLE);
        glDrawArrays(GL_TRIANGLE_STRIP, 0, FULLSCREEN_VERTEX_COUNT);

        // Combine blurred versions of the highlights over the original frame.
        glBindFramebuffer(GL_DRAW_FRAMEBUFFER, 0);
        glViewport(0, 0, w, h);
        glBindTexture(GL_TEXTURE_2D, highlights);
        glGenerateMipmap(GL_TEXTURE_2D);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
        shader.setBool("extract", false);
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
        glDeleteTextures(1, &highlights);
        glDeleteFramebuffers(1, &framebuffer);
        glDeleteVertexArrays(1, &vao);
        shader.cleanup();
    }
}
