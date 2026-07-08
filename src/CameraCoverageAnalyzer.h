#pragma once

#include <vector>
#include "Camera.h"
#include "Helpers/MainCamera.h"
#include "Helpers/Model.h"
#include "Helpers/Shader.h"
#include <numeric>
#include <chrono>
#include <glm/gtc/type_ptr.hpp>

class CameraCoverageAnalyzer {
public:
	int DEPTH_W = 1024;
	int DEPTH_H = 1024;
	int mode = 0;
	int maxVis = -1;
	float maxGSD = -1.f;

	CameraCoverageAnalyzer();
	~CameraCoverageAnalyzer();
	void analyze(Model& model, const std::vector<Camera>& cameras, bool useOVR);
	void colorize(Model& model);

private:
	GLuint depthArrayTex = 0;
	GLuint depthFBO = 0;
	GLuint ssboVisibility = 0, ssboMaxVis = 0;
	GLuint ssboGSD = 0, ssboMaxGSD = 0;
	int maxGSDTemp = -1;

	Shader visibilityProgram;
	Shader colorizeProgram;

	bool analyzeDone = false;

	void initDepthArray(int camCount);

	static void RenderDepthFromCamera(
		const MainCamera& cam,
		glm::mat4 projection,
		glm::mat4 modelMat,
		Shader& depthShader,
		Model& model,
		int width,
		int height);

	static void RenderDepthInstanced(
		const std::vector<MainCamera>& cameras,
		GLuint depthArrayTex,
		GLuint depthFBO,
		Shader& depthShader,
		Model& model,
		int width,
		int height,
		int instanceCount);
};
