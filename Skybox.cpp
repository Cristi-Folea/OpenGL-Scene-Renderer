#include "Skybox.hpp"
#include "stb_image.h"

namespace gps {
    void Skybox::initCube() {
        // Cele 8 colturi ale cubului, centrat in origine.
        float vertices[] = {
            -1, -1, -1,    1, -1, -1,    1, 1, -1,   -1, 1, -1,
            -1, -1,  1,    1, -1,  1,    1, 1,  1,   -1, 1,  1
        };

        // Doua triunghiuri pe fiecare fata, vazute din interior.
        unsigned int indices[] = {
            0, 1, 2,  0, 2, 3,
            4, 6, 5,  4, 7, 6,
            0, 3, 7,  0, 7, 4,
            1, 5, 6,  1, 6, 2,
            3, 2, 6,  3, 6, 7,
            0, 4, 5,  0, 5, 1
        };

        glGenVertexArrays(1, &vao);
        glBindVertexArray(vao);

        glGenBuffers(1, &vbo);
        glBindBuffer(GL_ARRAY_BUFFER, vbo);
        glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_STATIC_DRAW);
        glEnableVertexAttribArray(SKY_POSITION_LOCATION);
        glVertexAttribPointer(SKY_POSITION_LOCATION, SKY_POSITION_COMPONENTS, GL_FLOAT, GL_FALSE, 0, nullptr);

        glGenBuffers(1, &ebo);
        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ebo);
        glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(indices), indices, GL_STATIC_DRAW);
        glBindVertexArray(0);
    }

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
        initCube();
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
                  bool fogEnabled, const glm::vec3& fogColor) {
        shader.useShaderProgram();
        // Pastram rotatia camerei, fara translatie.
        shader.setMat4("view", glm::mat4(glm::mat3(view)));
        shader.setMat4("projection", projection);
        shader.setVec3("sunDirection", sunDirection);
        shader.setFloat("nightFactor", nightFactor);
        shader.setBool("fogEnabled", fogEnabled);
        shader.setVec3("fogColor", fogColor);

        glActiveTexture(GL_TEXTURE0 + SKY_DAY_UNIT);
        glBindTexture(GL_TEXTURE_CUBE_MAP, dayMap);
        glActiveTexture(GL_TEXTURE0 + SKY_NIGHT_UNIT);
        glBindTexture(GL_TEXTURE_CUBE_MAP, nightMap);
        glActiveTexture(GL_TEXTURE0);

        glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
        glDepthFunc(GL_LEQUAL);
        glDepthMask(GL_FALSE);
        glBindVertexArray(vao);
        glDrawElements(GL_TRIANGLES, CUBE_INDEX_COUNT, GL_UNSIGNED_INT, nullptr);
        glBindVertexArray(0);
        glDepthMask(GL_TRUE);
        glDepthFunc(GL_LESS);
    }

    void Skybox::cleanup() {
        glDeleteTextures(1, &dayMap);
        glDeleteTextures(1, &nightMap);
        glDeleteBuffers(1, &vbo);
        glDeleteBuffers(1, &ebo);
        glDeleteVertexArrays(1, &vao);
        shader.cleanup();
    }
}
