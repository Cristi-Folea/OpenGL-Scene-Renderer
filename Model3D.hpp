#ifndef Model3D_hpp
#define Model3D_hpp

#include "Mesh.hpp"

#include "tiny_obj_loader.h"
#include "stb_image.h"

#include <iostream>
#include <string>
#include <vector>

namespace gps {

    class Model3D {

    public:
        ~Model3D();
        void cleanup();
        void generateGrass(const Model3D& terrain, float density);

		bool LoadModel(std::string fileName);

		bool LoadModel(std::string fileName, std::string basePath);

		void Draw(gps::Shader& shaderProgram, GLuint whiteTexture, bool depthPass);

    private:
		// Component meshes - group of objects
        std::vector<gps::Mesh> meshes;

        struct Texture {
            std::string path;
            bool srgb;
            GLuint id;
        };
        std::vector<Texture> loadedTextures;

		// Does the parsing of the .obj file and fills in the data structure
		bool ReadOBJ(std::string fileName, std::string basePath);
        static Vertex ReadVertex(const tinyobj::attrib_t& attrib, const tinyobj::index_t& index);
        struct MaterialFields {
            bool ambient = false;
            bool diffuse = false;
            bool specular = false;
            bool emission = false;
            bool shininess = false;
        };

        void ReadMaterialFields(const std::string& path, std::vector<MaterialFields>& fields);
        Material ReadMaterial(const tinyobj::material_t& source, const std::string& basePath,
                              const MaterialFields& fields);

		// Retrieves a texture associated with the object - by its name and type
		GLuint LoadTexture(const std::string& path, bool srgb);

		// Reads the pixel data from an image file and loads it into the video memory
		GLuint ReadTextureFromFile(const char* file_name, bool srgb);
    };
}

#endif /* Model3D_hpp */
