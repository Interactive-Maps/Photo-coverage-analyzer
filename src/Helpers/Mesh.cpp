#include "Mesh.h"

Mesh::Mesh(std::vector<glm::vec4>&& positions, std::vector<uint32_t>&& colors, std::vector<unsigned int>&& indices)
	: positions(std::move(positions)), colors(std::move(colors)), indices(std::move(indices)) {
	setupMesh();
}

void Mesh::Draw(Shader& shader) {
	glBindVertexArray(VAO);
	glDrawElements(GL_TRIANGLES, indices.size(), GL_UNSIGNED_INT, 0);
	glBindVertexArray(0);
}

Mesh::~Mesh() {

	if (VBO_positions) glDeleteBuffers(1, &VBO_positions);
	if (VBO_colors)    glDeleteBuffers(1, &VBO_colors);
	if (EBO)           glDeleteBuffers(1, &EBO);
	if (VAO) glDeleteVertexArrays(1, &VAO);
}

void Mesh::setupMesh() {
	meshopt_optimizeVertexCache(indices.data(), indices.data(), indices.size(), positions.size());
	meshopt_optimizeOverdraw(indices.data(), indices.data(), indices.size(), reinterpret_cast<const float*>(positions.data()), positions.size(), sizeof(glm::vec4), 1.05f);
	meshopt_optimizeVertexFetch(positions.data(), indices.data(), indices.size(), positions.data(), positions.size(), sizeof(glm::vec4));

	glGenVertexArrays(1, &VAO);
	glBindVertexArray(VAO);

	glGenBuffers(1, &VBO_positions);
	glBindBuffer(GL_ARRAY_BUFFER, VBO_positions);
	glBufferData(GL_ARRAY_BUFFER, positions.size() * sizeof(glm::vec4), positions.data(), GL_STATIC_DRAW);

	glEnableVertexAttribArray(0);
	glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(glm::vec4), (void*)0);

	glGenBuffers(1, &VBO_colors);

	glBindBuffer(GL_SHADER_STORAGE_BUFFER, VBO_colors);
	glBufferData(GL_SHADER_STORAGE_BUFFER, colors.size() * sizeof(uint32_t), colors.data(), GL_DYNAMIC_COPY);

	glBindBuffer(GL_ARRAY_BUFFER, VBO_colors);
	glEnableVertexAttribArray(1);
	glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(uint32_t), (void*)0);

	glGenBuffers(1, &EBO);
	glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, EBO);
	glBufferData(GL_ELEMENT_ARRAY_BUFFER, indices.size() * sizeof(unsigned int), indices.data(), GL_STATIC_DRAW);

	glBindVertexArray(0);
}