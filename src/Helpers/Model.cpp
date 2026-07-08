#include "Model.h"
#include "Logger.h"

Model::Model(const std::string& path) {
	loadModel(path);
}

void Model::Draw(Shader& shader) {
	for (int i = 0; i < meshes.size(); i++) {
		meshes[i].Draw(shader);
	}
}

void Model::loadModel(const std::string& path) {
	Assimp::Importer importer;
	importer.SetPropertyInteger(AI_CONFIG_PP_RVC_FLAGS,
		aiComponent_TANGENTS_AND_BITANGENTS |
		aiComponent_BONEWEIGHTS |
		aiComponent_ANIMATIONS | aiComponent_CAMERAS | aiComponent_LIGHTS | aiComponent_MATERIALS | aiComponent_TEXCOORDS | aiComponent_TEXTURES);

	Log::Info("READ FILE START");
	const aiScene* scene = importer.ReadFile(path, aiProcess_Triangulate | aiProcess_OptimizeGraph | aiProcess_OptimizeMeshes); // | aiProcess_PreTransformVertices
	Log::Info("READ FILE END");

	if (!scene || scene->mFlags & AI_SCENE_FLAGS_INCOMPLETE || !scene->mRootNode) {
		Log::Error("ERROR::ASSIMP::" + *importer.GetErrorString());
		return;
	}

	unsigned long long totalVerts = 0;
	for (unsigned int i = 0; i < scene->mNumMeshes; i++) {
		totalVerts += scene->mMeshes[i]->mNumVertices;
	}
	Log::Info("Total vertices: " + std::to_string(totalVerts));

	directory = path.substr(0, path.find_last_of('/'));

	glm::dvec3 bbMin(DBL_MAX);
	glm::dvec3 bbMax(-DBL_MAX);

	for (unsigned int m = 0; m < scene->mNumMeshes; m++) {
		aiMesh* mesh = scene->mMeshes[m];

		for (unsigned int i = 0; i < mesh->mNumVertices; i++) {
			const aiVector3d& v = mesh->mVertices[i];

			bbMin.x = std::min(bbMin.x, v.x);
			bbMin.y = std::min(bbMin.y, v.y);
			bbMin.z = std::min(bbMin.z, v.z);

			bbMax.x = std::max(bbMax.x, v.x);
			bbMax.y = std::max(bbMax.y, v.y);
			bbMax.z = std::max(bbMax.z, v.z);
		}
	}
	modelOrigin = (bbMin + bbMax) * 0.5;

	Log::Info("Model center", modelOrigin);

	processNode(scene->mRootNode, scene);
}

void Model::processNode(aiNode* node, const aiScene* scene) {
	// process all the node's meshes (if any)
	for (unsigned int i = 0; i < node->mNumMeshes; i++) {
		aiMesh* mesh = scene->mMeshes[node->mMeshes[i]];
		meshes.push_back(processMesh(mesh, scene));
	}

	// then do the same for each of its children
	for (unsigned int i = 0; i < node->mNumChildren; i++) {
		processNode(node->mChildren[i], scene);
	}
}

Mesh Model::processMesh(aiMesh* mesh, const aiScene* scene) {
	std::vector<glm::vec4> positions(mesh->mNumVertices);
	std::vector<uint32_t> colors(mesh->mNumVertices, 0);
	std::vector<unsigned int> indices;
	indices.reserve(mesh->mNumFaces * 3);

	for (unsigned int i = 0; i < mesh->mNumVertices; i++) {
		const aiVector3d& v = mesh->mVertices[i];
		glm::dvec3 posD(v.x, v.y, v.z);
		glm::dvec3 local = posD - modelOrigin;
		glm::dvec3 rotated(
			local.x,
			local.z,
			-local.y
		);

		positions[i] = glm::vec4(rotated, 1.0f);
	}

	for (unsigned int i = 0; i < mesh->mNumFaces; i++) {
		const aiFace& face = mesh->mFaces[i];
		indices.push_back(face.mIndices[0]); // Triangulation is enabled
		indices.push_back(face.mIndices[1]);
		indices.push_back(face.mIndices[2]);
		//for (unsigned int j = 0; j < face.mNumIndices; j++) {
		//	indices.push_back(face.mIndices[j]);
		//}
	}
	return Mesh(std::move(positions), std::move(colors), std::move(indices));
}
