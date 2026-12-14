#ifndef Mesh_hpp
#define Mesh_hpp

#if defined (__APPLE__)
    #define GL_SILENCE_DEPRECATION
    #include <OpenGL/gl3.h>
#else
    #define GLEW_STATIC
    #include <GL/glew.h>
#endif

#include <glm/glm.hpp>

#include "Shader.hpp"

#include <string>
#include <vector>

#define ALPHA_CUTOFF 0.5

// Unitatile de textura sunt comune tuturor shaderelor.
constexpr int diffuseUnit = 0, specularUnit = 1, emissionUnit = 2;

namespace gps {

    struct Vertex {

        glm::vec3 Position;
        glm::vec3 Normal;
        glm::vec2 TexCoords;
    };

    struct Material {
        std::string name;
        glm::vec3 ambient{1.0f};
        glm::vec3 diffuse{0.8f};
        glm::vec3 specular{0.0f};
        glm::vec3 emission{0.0f};
        float shininess = 16.0f;
        float opacity = 1.0f;

        GLuint diffuseMap = 0;
        GLuint specularMap = 0;
        GLuint emissionMap = 0;
    };

    struct Buffers {
        GLuint VAO;
        GLuint VBO;
    };

    class Mesh {

    public:
        std::vector<Vertex> vertices;
        Material material;
        bool grass = false;

        Mesh(std::vector<Vertex> vertices, Material material);
        Buffers getBuffers();
        void Draw(gps::Shader& shader, GLuint whiteTexture, bool depthPass);

    private:
        /*  Render data  */
        Buffers buffers;

	    // Initializes all the buffer objects/arrays
	    void setupMesh();

    };

}
#endif /* Mesh_hpp */
