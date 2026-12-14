#include "Model3D.hpp"
#include <fstream>
#include <sstream>
#include <map>
#include <utility>
#include <random>

namespace gps {

	bool Model3D::LoadModel(std::string fileName) {

        std::string basePath = fileName.substr(0, fileName.find_last_of('/')) + "/";
        return ReadOBJ(fileName, basePath);
	}

    bool Model3D::LoadModel(std::string fileName, std::string basePath)	{

        return ReadOBJ(fileName, basePath);
	}

    void Model3D::generateGrass(const Model3D& terrain, float density) {
        std::mt19937 rng(42);
        std::uniform_real_distribution<float> distribution(0, 1);
        auto rand01 = [&]() { return distribution(rng); };

        auto randomPoint = [&](glm::vec3 a, glm::vec3 ab, glm::vec3 ac) {
            float u = rand01();
            float v = rand01();
            // Reflectam punctele din afara triunghiului inapoi in interior.
            if (u + v > 1) {
                u = 1 - u;
                v = 1 - v;
            }
            return a + u * ab + v * ac;
        };

        std::vector<Vertex> roots;
        for (const auto& mesh : terrain.meshes) {
            const auto& vertices = mesh.vertices;
            for (size_t i = 0; i + 2 < vertices.size(); i += 3) {
                glm::vec3 a = vertices[i].Position;
                glm::vec3 ab = vertices[i + 1].Position - a;
                glm::vec3 ac = vertices[i + 2].Position - a;
                glm::vec3 normal = glm::cross(ab, ac);
                if (normal.y <= 0) continue;

                float areaXZ = normal.y * 0.5f;
                int count = int(areaXZ * density + rand01());
                normal = glm::normalize(normal);
                for (int j = 0; j < count; ++j) {
                    glm::vec3 position = randomPoint(a, ab, ac);
                    roots.push_back({position, normal, {rand01(), rand01()}});
                }
            }
        }
        if (roots.empty()) return;
        Mesh& grassMesh = meshes.emplace_back(std::move(roots), Material{});
        grassMesh.grass = true;
        // O pozitie, o normala si doua valori aleatoare pentru fiecare fir.
        glBindVertexArray(grassMesh.getBuffers().VAO);
        for (int i = 0; i < 3; ++i)
            glVertexAttribDivisor(i, 1);
        glBindVertexArray(0);
    }

	// Draw each mesh from the model
	void Model3D::Draw(gps::Shader& shaderProgram, GLuint whiteTexture, bool depthPass) {

		for (int i = 0; i < meshes.size(); i++)
			meshes[i].Draw(shaderProgram, whiteTexture, depthPass);
	}

	// Does the parsing of the .obj file and fills in the data structure
	bool Model3D::ReadOBJ(std::string fileName, std::string basePath) {

        std::cout << "Loading : " << fileName << std::endl;
		tinyobj::attrib_t attrib;
		std::vector<tinyobj::shape_t> shapes;
		std::vector<tinyobj::material_t> materials;

		std::string err;
		bool ret = tinyobj::LoadObj(&attrib, &shapes, &materials, &err, fileName.c_str(), basePath.c_str(), GL_TRUE);

		if (!err.empty()) {

			// `err` may contain warning message.
			std::cerr << err << std::endl;
		}

        if (!ret)
            return false;

		std::cout << "# of shapes    : " << shapes.size() << std::endl;
		std::cout << "# of materials : " << materials.size() << std::endl;

        // Read only as far as the last material library in the OBJ.
        std::vector<MaterialFields> fields;
        std::ifstream obj(fileName);
        std::string line;
        while (fields.size() < materials.size() && std::getline(obj, line)) {
            if (line.find("mtllib") == std::string::npos)
                continue;

            std::istringstream row(line);
            std::string key, library;
            row >> key >> library;
            if (key == "mtllib")
                ReadMaterialFields(basePath + library, fields);
        }
        fields.resize(materials.size());

        for (const auto& shape : shapes) {
            const auto& mesh = shape.mesh;
            std::map<int, std::vector<Vertex>> verticesByMaterial;
            size_t offset = 0;

            // A single OBJ shape can use several materials.
            for (size_t face = 0; face < mesh.num_face_vertices.size(); ++face) {
                int materialId = -1;
                if (face < mesh.material_ids.size())
                    materialId = mesh.material_ids[face];

                auto& vertices = verticesByMaterial[materialId];
                for (int i = 0; i < mesh.num_face_vertices[face]; ++i) {
                    vertices.push_back(ReadVertex(attrib, mesh.indices[offset]));
                    ++offset;
                }
            }

            // Lab 4: varfurile sunt deja in ordinea triunghiurilor, fara indici suplimentari 0, 1, 2, ...
            for (auto& [materialId, vertices] : verticesByMaterial) {
                Material material;
                if (materialId >= 0 && materialId < materials.size())
                    material = ReadMaterial(materials[materialId], basePath, fields[materialId]);

                meshes.push_back(Mesh(std::move(vertices), material));
            }
        }
        return true;
    }

    // TinyObjLoader reads the values, but treats both missing colors and black as zero.
    // Keep the same material order as the newmtl declarations.
    void Model3D::ReadMaterialFields(const std::string& path, std::vector<MaterialFields>& fields) {
        std::ifstream file(path);
        std::string line;
        int id = -1;
        while (std::getline(file, line)) {
            std::istringstream row(line);
            std::string key;
            row >> key;
            if (key == "newmtl") {
                id = fields.size();
                fields.push_back(MaterialFields());
            }
            if (id < 0)
                continue;

            if (key == "Ka") fields[id].ambient = true;
            if (key == "Kd") fields[id].diffuse = true;
            if (key == "Ks") fields[id].specular = true;
            if (key == "Ke") fields[id].emission = true;
            if (key == "Ns") fields[id].shininess = true;
        }
    }

    Vertex Model3D::ReadVertex(const tinyobj::attrib_t& attrib, const tinyobj::index_t& index) {
        Vertex vertex;
        const auto& positions = attrib.vertices;
        int pos = 3 * index.vertex_index;
        vertex.Position = glm::vec3(positions[pos], positions[pos + 1], positions[pos + 2]);

        vertex.Normal = glm::vec3(0, 1, 0);
        if (index.normal_index >= 0) {
            const auto& normals = attrib.normals;
            int n = 3 * index.normal_index;
            vertex.Normal = glm::vec3(normals[n], normals[n + 1], normals[n + 2]);
        }

        vertex.TexCoords = glm::vec2(0);
        if (index.texcoord_index >= 0) {
            int uv = 2 * index.texcoord_index;
            vertex.TexCoords = glm::vec2(attrib.texcoords[uv], attrib.texcoords[uv + 1]);
        }

        return vertex;
    }

    Material Model3D::ReadMaterial(const tinyobj::material_t& source, const std::string& basePath,
                                   const MaterialFields& fields) {
        Material material;
        material.name = source.name;
        material.opacity = source.dissolve;
        if (fields.shininess)
            material.shininess = source.shininess;

        if (!source.diffuse_texname.empty())
            material.diffuseMap = LoadTexture(basePath + source.diffuse_texname, true);
        if (!source.specular_texname.empty())
            material.specularMap = LoadTexture(basePath + source.specular_texname, false);
        if (!source.emissive_texname.empty())
            material.emissionMap = LoadTexture(basePath + source.emissive_texname, true);

        if (fields.ambient)
            material.ambient = glm::vec3(source.ambient[0], source.ambient[1], source.ambient[2]);

        // White keeps the original texture color when the MTL omits the tint.
        if (fields.diffuse)
            material.diffuse = glm::vec3(source.diffuse[0], source.diffuse[1], source.diffuse[2]);
        else if (material.diffuseMap)
            material.diffuse = glm::vec3(1.0f);

        if (fields.specular)
            material.specular = glm::vec3(source.specular[0], source.specular[1], source.specular[2]);
        else if (material.specularMap)
            material.specular = glm::vec3(1.0f);

        if (fields.emission)
            material.emission = glm::vec3(source.emission[0], source.emission[1], source.emission[2]);
        else if (material.emissionMap)
            material.emission = glm::vec3(1.0f);

        return material;
    }

    GLuint Model3D::LoadTexture(const std::string& path, bool srgb) {
        // The same image can be loaded as either color or linear data.
        for (size_t i = 0; i < loadedTextures.size(); i++) {
            if (loadedTextures[i].path == path && loadedTextures[i].srgb == srgb)
                return loadedTextures[i].id;
        }

        Texture texture;
        texture.path = path;
        texture.srgb = srgb;
        texture.id = ReadTextureFromFile(path.c_str(), srgb);
        loadedTextures.push_back(texture);
        return texture.id;
    }

	// Reads the pixel data from an image file and loads it into the video memory
	GLuint Model3D::ReadTextureFromFile(const char* file_name, bool srgb) {

		int x, y, n;
		stbi_set_flip_vertically_on_load(true);
		unsigned char* image_data = stbi_load(file_name, &x, &y, &n, STBI_rgb_alpha);
		stbi_set_flip_vertically_on_load(false); // Skybox-ul pastreaza orientarea originala.

		if (!image_data) {
			fprintf(stderr, "ERROR: could not load %s\n", file_name);
			return 0;
		}
		// NPOT check
		if ((x & (x - 1)) != 0 || (y & (y - 1)) != 0) {
			fprintf(
				stderr, "WARNING: texture %s is not power-of-2 dimensions\n", file_name
			);
		}

		GLuint textureID;
		glGenTextures(1, &textureID);
		glBindTexture(GL_TEXTURE_2D, textureID);
		glTexImage2D(
			GL_TEXTURE_2D,
			0,
			srgb ? GL_SRGB8_ALPHA8 : GL_RGBA8,
			x,
			y,
			0,
			GL_RGBA,
			GL_UNSIGNED_BYTE,
			image_data
		);
		stbi_image_free(image_data);
		glGenerateMipmap(GL_TEXTURE_2D);

		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
		glBindTexture(GL_TEXTURE_2D, 0);

		return textureID;
	}

	Model3D::~Model3D() {
        cleanup();
    }

    void Model3D::cleanup() {

        for (size_t i = 0; i < loadedTextures.size(); i++)
            glDeleteTextures(1, &loadedTextures[i].id);

        for (size_t i = 0; i < meshes.size(); i++) {

            GLuint VBO = meshes.at(i).getBuffers().VBO;
            GLuint VAO = meshes.at(i).getBuffers().VAO;
            glDeleteBuffers(1, &VBO);
            glDeleteVertexArrays(1, &VAO);
        }
        loadedTextures.clear();
        meshes.clear();
    }
}
