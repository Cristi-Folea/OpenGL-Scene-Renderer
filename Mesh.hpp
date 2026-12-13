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


// Materiale fara valori explicite in MTL
#define DEFAULT_MATERIAL_DIFFUSE 0.8f
#define DEFAULT_MATERIAL_SHININESS 32.0f
#define ALPHA_CUTOFF 0.5f          // Acelasi prag pentru scena si umbre.

#define DIFFUSE_TEXTURE_UNIT 0
#define SPECULAR_TEXTURE_UNIT 1
#define EMISSION_TEXTURE_UNIT 2

// Formatul varfurilor, conform layout-urilor din shaderele .vert
#define POSITION_LOCATION 0
#define NORMAL_LOCATION 1
#define UV_LOCATION 2
#define POSITION_COMPONENTS 3
#define NORMAL_COMPONENTS 3
#define UV_COMPONENTS 2

namespace gps {

    struct Vertex {

        glm::vec3 Position;
        glm::vec3 Normal;
        glm::vec2 TexCoords;
    };

    struct Material {
        std::string name;
        glm::vec3 ambient{1.0f};
        glm::vec3 diffuse{DEFAULT_MATERIAL_DIFFUSE};
        glm::vec3 specular{0.0f};
        glm::vec3 emission{0.0f};
        float shininess = DEFAULT_MATERIAL_SHININESS;
        float opacity = 1.0f;

        // Borrowed from Model3D. Zero selects the shared white texture.
        GLuint diffuseMap = 0;
        GLuint specularMap = 0;
        GLuint emissionMap = 0;
    };

    struct Buffers {
        GLuint VAO;
        GLuint VBO;
        GLuint EBO;
    };

    class Mesh {

    public:
        std::vector<Vertex> vertices;
        std::vector<GLuint> indices;
        Material material;

        Mesh(std::vector<Vertex> vertices, std::vector<GLuint> indices, Material material);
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
