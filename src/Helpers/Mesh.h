#pragma once
#include <glm/glm.hpp>
#include <string>
#include "Shader.h"
#include <meshoptimizer.h>

class Mesh {
public:
	std::vector<glm::vec4> positions;
	std::vector<uint32_t> colors;
	std::vector<unsigned int> indices;

	unsigned int VAO = 0, VBO_positions = 0, VBO_colors = 0, EBO = 0;

	Mesh(std::vector<glm::vec4>&& positions, std::vector<uint32_t>&& colors, std::vector<unsigned int>&& indices);
	void Draw(Shader& shader);

	Mesh(const Mesh&) = delete;
	Mesh& operator=(const Mesh&) = delete;
    Mesh(Mesh&& other) noexcept
        : positions(std::move(other.positions)),
        colors(std::move(other.colors)),
        indices(std::move(other.indices)),
        VAO(std::exchange(other.VAO, 0)),
        VBO_positions(std::exchange(other.VBO_positions, 0)),
        VBO_colors(std::exchange(other.VBO_colors, 0)),
		EBO(std::exchange(other.EBO, 0)) {
	}

    Mesh& operator=(Mesh&& other) noexcept {
        if (this != &other) {
            if (VBO_positions) glDeleteBuffers(1, &VBO_positions);
            if (VBO_colors)    glDeleteBuffers(1, &VBO_colors);
            if (EBO)           glDeleteBuffers(1, &EBO);
            if (VAO)           glDeleteVertexArrays(1, &VAO);

            VAO = other.VAO;
            VBO_positions = other.VBO_positions;
            VBO_colors = other.VBO_colors;
            EBO = other.EBO;

            positions = std::move(other.positions);
            colors = std::move(other.colors);
            indices = std::move(other.indices);

            other.VAO = 0;
            other.VBO_positions = 0;
            other.VBO_colors = 0;
            other.EBO = 0;
        }
        return *this;
    }


	~Mesh();

private:
	void setupMesh();
};