#pragma once
//#define ASSIMP_DOUBLE_PRECISION // https://github.com/assimp/assimp/issues/6362
#include <assimp/Importer.hpp>
#include <assimp/scene.h>
#include <assimp/postprocess.h>

#include <string>
#include "Shader.h"
#include "Mesh.h"


class Model {
public:
	std::vector<Mesh> meshes;

	glm::dvec3 modelOrigin = glm::dvec3(0.0);

	Model(const std::string& path);

	void Draw(Shader& shader);

private:
	std::string directory;

	void loadModel(const std::string& path);

	void processNode(aiNode* node, const aiScene* scene);

	Mesh processMesh(aiMesh* mesh, const aiScene* scene);
};
