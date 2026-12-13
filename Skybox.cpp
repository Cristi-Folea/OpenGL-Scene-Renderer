#include "Skybox.hpp"
#include <iostream>
#include "stb_image.h"

namespace gps {
    bool Skybox::loadCubemap(GLuint& texture, const std::string& folder) {
        // Ordinea OpenGL: +X, -X, +Y, -Y, +Z, -Z.
        std::string faces[] = {"right.png", "left.png", "top.png", "bottom.png", "front.png", "back.png"};
        glGenTextures(1, &texture);
        glBindTexture(GL_TEXTURE_CUBE_MAP, texture);

        int size = 0;
        for (int i = 0; i < CUBEMAP_FACE_COUNT; i++) {
            std::string path = folder + faces[i];
            int width, height, channels;
            unsigned char* pixels = stbi_load(path.c_str(), &width, &height, &channels, STBI_rgb_alpha);
            if (!pixels || width != height || (i > 0 && width != size)) {
                std::cerr << "Invalid cubemap face: " << path << std::endl;
                stbi_image_free(pixels);
                return false;
            }
            size = width;
            glTexImage2D(GL_TEXTURE_CUBE_MAP_POSITIVE_X + i, 0, GL_SRGB8_ALPHA8,
                         width, height, 0, GL_RGBA, GL_UNSIGNED_BYTE, pixels);
            stbi_image_free(pixels);
        }

        glGenerateMipmap(GL_TEXTURE_CUBE_MAP);
        glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
        glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_R, GL_CLAMP_TO_EDGE);
        return true;
    }

    bool Skybox::init() {
        glGenVertexArrays(1, &vao);
        glEnable(GL_TEXTURE_CUBE_MAP_SEAMLESS);
        shader.loadShader("../shaders/skybox.vert", "../shaders/skybox.frag");
        shader.useShaderProgram();
        shader.setInt("dayMap", SKY_DAY_UNIT);
        shader.setInt("nightMap", SKY_NIGHT_UNIT);

        return loadCubemap(dayMap, "../textures/skybox/day/") &&
               loadCubemap(nightMap, "../textures/skybox/night/");
    }

    void Skybox::draw(const glm::mat4& view, const glm::mat4& projection,
                      const glm::vec3& sunDirection, float nightFactor,
                      const glm::vec3* fogColor) {
        shader.useShaderProgram();
        // Din coordonate de ecran in directii, fara translatia camerei.
        shader.setMat4("inverseVP", glm::inverse(projection * glm::mat4(glm::mat3(view))));
        shader.setVec3("sunDirection", sunDirection);
        shader.setFloat("nightFactor", nightFactor);
        shader.setBool("fogEnabled", fogColor != nullptr);
        if (fogColor) shader.setVec3("fogColor", *fogColor);

        glActiveTexture(GL_TEXTURE0 + SKY_DAY_UNIT);
        glBindTexture(GL_TEXTURE_CUBE_MAP, dayMap);
        glActiveTexture(GL_TEXTURE0 + SKY_NIGHT_UNIT);
        glBindTexture(GL_TEXTURE_CUBE_MAP, nightMap);
        glActiveTexture(GL_TEXTURE0);

        glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
        glDepthFunc(GL_LEQUAL);
        glDepthMask(GL_FALSE);
        glBindVertexArray(vao);
        glDrawArrays(GL_TRIANGLES, 0, 3);
        glBindVertexArray(0);
        glDepthMask(GL_TRUE);
        glDepthFunc(GL_LESS);
    }

    void Skybox::cleanup() {
        glDeleteTextures(1, &dayMap);
        glDeleteTextures(1, &nightMap);
        glDeleteVertexArrays(1, &vao);
        shader.cleanup();
    }
}
