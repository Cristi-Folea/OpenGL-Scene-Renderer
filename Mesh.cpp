#include "Mesh.hpp"
#include <utility>

namespace gps {

    Mesh::Mesh(std::vector<Vertex> vertices, std::vector<GLuint> indices, Material material)
        : vertices(std::move(vertices)), indices(std::move(indices)), material(std::move(material)) {
        setupMesh();
    }

    Buffers Mesh::getBuffers() {
        return buffers;
    }

    static void bindTexture(int unit, GLuint texture, GLuint whiteTexture) {
        if (texture == 0)
            texture = whiteTexture;

        glActiveTexture(GL_TEXTURE0 + unit);
        glBindTexture(GL_TEXTURE_2D, texture);
    }

    void Mesh::Draw(gps::Shader& shader, GLuint whiteTexture, bool depthPass) {
        // Alpha from the diffuse texture is used in both passes.
        bindTexture(DIFFUSE_TEXTURE_UNIT, material.diffuseMap, whiteTexture);
        if (!depthPass) {
            bindTexture(SPECULAR_TEXTURE_UNIT, material.specularMap, whiteTexture);
            bindTexture(EMISSION_TEXTURE_UNIT, material.emissionMap, whiteTexture);
            shader.setVec3("materialDiffuse", material.diffuse);
            shader.setVec3("materialAmbient", material.ambient);
            shader.setVec3("materialSpecular", material.specular);
            shader.setVec3("materialEmission", material.emission);
            shader.setFloat("shininess", material.shininess);
            shader.setBool("carLamp", material.name == "Lights_Body" || material.name == "Lights");
            shader.setBool("entrance", material.name == "Material.056");
            shader.setBool("signPanel", material.name == "Material.061");
            glActiveTexture(GL_TEXTURE0);
        }

        glBindVertexArray(buffers.VAO);
        glDrawElements(GL_TRIANGLES, static_cast<GLsizei>(indices.size()), GL_UNSIGNED_INT, nullptr);
        glBindVertexArray(0);
    }

	// Initializes all the buffer objects/arrays
	void Mesh::setupMesh() {

		// Create buffers/arrays
		glGenVertexArrays(1, &this->buffers.VAO);
		glGenBuffers(1, &this->buffers.VBO);
		glGenBuffers(1, &this->buffers.EBO);

		glBindVertexArray(this->buffers.VAO);
		// Load data into vertex buffers
		glBindBuffer(GL_ARRAY_BUFFER, this->buffers.VBO);
		glBufferData(GL_ARRAY_BUFFER, this->vertices.size() * sizeof(Vertex), &this->vertices[0], GL_STATIC_DRAW);

		glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, this->buffers.EBO);
		glBufferData(GL_ELEMENT_ARRAY_BUFFER, this->indices.size() * sizeof(GLuint), &this->indices[0], GL_STATIC_DRAW);

		// Set the vertex attribute pointers
		// Vertex Positions
		glEnableVertexAttribArray(POSITION_LOCATION);
		glVertexAttribPointer(POSITION_LOCATION, POSITION_COMPONENTS, GL_FLOAT, GL_FALSE, sizeof(Vertex), (GLvoid*)0);
		// Vertex Normals
		glEnableVertexAttribArray(NORMAL_LOCATION);
		glVertexAttribPointer(NORMAL_LOCATION, NORMAL_COMPONENTS, GL_FLOAT, GL_FALSE, sizeof(Vertex), (GLvoid*)offsetof(Vertex, Normal));
		// Vertex Texture Coords
		glEnableVertexAttribArray(UV_LOCATION);
		glVertexAttribPointer(UV_LOCATION, UV_COMPONENTS, GL_FLOAT, GL_FALSE, sizeof(Vertex), (GLvoid*)offsetof(Vertex, TexCoords));

		glBindVertexArray(0);
	}
}
