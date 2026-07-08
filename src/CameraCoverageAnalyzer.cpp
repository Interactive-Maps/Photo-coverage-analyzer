#pragma once

#include "CameraCoverageAnalyzer.h"
#include "Helpers/Logger.h"
//#define DEBUG
#include "depth.vs.h"
#include "depth.fs.h"
#include "depthOVR.vs.h"
#include "visibility.compute.h"
#include "colorize.compute.h"

void CameraCoverageAnalyzer::RenderDepthFromCamera(
	const MainCamera& cam,
	glm::mat4 projection,
	glm::mat4 modelMat,
	Shader& depthShader,
	Model& model,
	int width,
	int height) {
	glViewport(0, 0, width, height);
	glClear(GL_DEPTH_BUFFER_BIT);

	depthShader.use();
	glm::mat4 view = cam.GetViewMatrix();
	depthShader.setMat4("view", glm::value_ptr(view));
	depthShader.setMat4("projection", glm::value_ptr(projection));
	depthShader.setMat4("model", glm::value_ptr(modelMat));

	model.Draw(depthShader);
}

void CameraCoverageAnalyzer::RenderDepthInstanced(
	const std::vector<MainCamera>& cameras,
	GLuint depthArrayTex,
	GLuint depthFBO,
	Shader& depthShader,
	Model& model,
	int width,
	int height,
	int instanceCount) {
	depthShader.use();

	glm::mat4 modelMat(1.0f);
	depthShader.setMat4("model", glm::value_ptr(modelMat));

	for (auto& mesh : model.meshes) {
		glBindVertexArray(mesh.VAO);
		glDrawElementsInstanced(
			GL_TRIANGLES,
			static_cast<GLsizei>(mesh.indices.size()),
			GL_UNSIGNED_INT,
			0,
			instanceCount
		);
	}
}


void CameraCoverageAnalyzer::initDepthArray(int camCount) {
	glGenTextures(1, &depthArrayTex);
	glBindTexture(GL_TEXTURE_2D_ARRAY, depthArrayTex);

	glTexImage3D(
		GL_TEXTURE_2D_ARRAY,
		0,
		GL_DEPTH_COMPONENT16,
		DEPTH_W,
		DEPTH_H,
		camCount,
		0,
		GL_DEPTH_COMPONENT,
		GL_FLOAT,
		nullptr
	);
	glBindTexture(GL_TEXTURE_2D_ARRAY, depthArrayTex);
	glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_COMPARE_MODE, GL_NONE);

	glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
	glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
	glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_BORDER);
	glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_BORDER);

	float borderColor[] = { 1,1,1,1 };
	glTexParameterfv(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_BORDER_COLOR, borderColor);

	// FBO
	glGenFramebuffers(1, &depthFBO);
}

CameraCoverageAnalyzer::CameraCoverageAnalyzer() {
	visibilityProgram = Shader();
	//visibilityProgram.addShaderFromFile(GL_COMPUTE_SHADER, "Shaders/visibility.compute");
	visibilityProgram.addShaderFromSource(GL_COMPUTE_SHADER, visibility_compute);
	visibilityProgram.link();

	colorizeProgram = Shader();
	//colorizeProgram.addShaderFromFile(GL_COMPUTE_SHADER, "Shaders/colorize.compute");
	colorizeProgram.addShaderFromSource(GL_COMPUTE_SHADER, colorize_compute);
	colorizeProgram.link();
}
CameraCoverageAnalyzer::~CameraCoverageAnalyzer() {
	glDeleteBuffers(1, &ssboVisibility);
	glDeleteBuffers(1, &ssboMaxVis);
	glDeleteBuffers(1, &ssboGSD);
	glDeleteBuffers(1, &ssboMaxGSD);
}

void CameraCoverageAnalyzer::analyze(Model& model, const std::vector<Camera>& cameras, bool useOVR) {
#ifdef DEBUG
	auto t0_total = std::chrono::high_resolution_clock::now();
#endif
	/*for (auto& mesh : model.meshes)
	{
		OptimizeMesh(mesh);
	}*/
	// 4) SSBO: cameras pv matrix
	std::vector<glm::mat4> pv;
	pv.reserve(cameras.size());
	for (auto& cam : cameras)
		pv.push_back(cam.projection * cam.view);

	GLuint ssboPV = 0;
	glGenBuffers(1, &ssboPV);
	glBindBuffer(GL_SHADER_STORAGE_BUFFER, ssboPV);
	glBufferData(GL_SHADER_STORAGE_BUFFER,
		pv.size() * sizeof(glm::mat4),
		pv.data(),
		GL_STATIC_DRAW);
	glBindBufferBase(GL_SHADER_STORAGE_BUFFER, 1, ssboPV);

	std::vector<glm::vec4> camPos;
	camPos.reserve(cameras.size());
	for (auto& cam : cameras)
		camPos.emplace_back(cam.position, 1.0f);

	GLuint ssboCamPos = 0;
	glGenBuffers(1, &ssboCamPos);
	glBindBuffer(GL_SHADER_STORAGE_BUFFER, ssboCamPos);
	glBufferData(GL_SHADER_STORAGE_BUFFER,
		camPos.size() * sizeof(glm::vec4),
		camPos.data(),
		GL_STATIC_DRAW);
	glBindBufferBase(GL_SHADER_STORAGE_BUFFER, 6, ssboCamPos);

	initDepthArray(cameras.size());

	glBindFramebuffer(GL_FRAMEBUFFER, depthFBO);
	glEnable(GL_DEPTH_TEST);
	glDepthMask(GL_TRUE);
	glDepthFunc(GL_LESS);
	glDrawBuffer(GL_NONE);
	glReadBuffer(GL_NONE);
	glClearDepth(1.0);
	glColorMask(GL_FALSE, GL_FALSE, GL_FALSE, GL_FALSE);

	const int camCount = static_cast<int>(cameras.size());
	glm::mat4 modelX(1.0f);

#ifdef DEBUG
	glFinish();
	auto t0_depth = std::chrono::high_resolution_clock::now();
#endif

	int base = 0;
	if (useOVR) {
		int maxViews;
		glGetIntegerv(GL_MAX_VIEWS_OVR, &maxViews);

		Shader depthShader;
		//std::string src = depthShader.loadFile("Shaders/depthOVR.vs");
		std::string src = depthOVR_vs;

		auto pos = src.find("#define NUM_VIEWS");
		if (pos != std::string::npos) {
			auto end = src.find('\n', pos);
			src.replace(pos, end - pos,
				"#define NUM_VIEWS " + std::to_string(maxViews));
		}
		depthShader.addShaderFromSource(GL_VERTEX_SHADER, src);
		//depthShader.addShaderFromFile(GL_FRAGMENT_SHADER, "Shaders/depth.fs");
		depthShader.addShaderFromSource(GL_FRAGMENT_SHADER, depth_fs);
		depthShader.link();

		for (; base + maxViews < camCount; base += maxViews) {
			glFramebufferTextureMultiviewOVR(
				GL_FRAMEBUFFER,
				GL_DEPTH_ATTACHMENT,
				depthArrayTex,
				0,          // level
				base,       // baseViewIndex - przesuwamy się po warstwach
				maxViews   // numViews <= maxViews
			);

			GLenum status = glCheckFramebufferStatus(GL_FRAMEBUFFER);
			if (status != GL_FRAMEBUFFER_COMPLETE) {
				Log::Error(std::format("Depth FBO incomplete in batch! status = 0x{:X}", status));
			}

			glViewport(0, 0, DEPTH_W, DEPTH_H);
			glClear(GL_DEPTH_BUFFER_BIT);

			depthShader.use();
			depthShader.setMat4("model", glm::value_ptr(modelX));
			depthShader.setInt("baseViewIndex", base);

			for (auto& mesh : model.meshes) {
				glBindVertexArray(mesh.VAO);
				glDrawElements(GL_TRIANGLES,
					static_cast<GLsizei>(mesh.indices.size()),
					GL_UNSIGNED_INT,
					0);
			}
		}
	}
	if (!useOVR || base < camCount) {
		Shader depthShader;
		//depthShader.addShaderFromFile(GL_VERTEX_SHADER, "Shaders/depth.vs");
		depthShader.addShaderFromSource(GL_VERTEX_SHADER, depth_vs);
		//depthShader.addShaderFromFile(GL_FRAGMENT_SHADER, "Shaders/depth.fs");
		depthShader.addShaderFromSource(GL_FRAGMENT_SHADER, depth_fs);
		depthShader.link();

		for (int i = base; i < camCount; ++i) {
			glFramebufferTextureLayer(
				GL_FRAMEBUFFER,
				GL_DEPTH_ATTACHMENT,
				depthArrayTex,
				0,
				i
			);

			GLenum status = glCheckFramebufferStatus(GL_FRAMEBUFFER);
			if (status != GL_FRAMEBUFFER_COMPLETE) {
				Log::Error(std::format("Depth FBO (layer) incomplete! status = 0x{:X}", status));
			}

			glViewport(0, 0, DEPTH_W, DEPTH_H);
			glClear(GL_DEPTH_BUFFER_BIT);

			glm::mat4 proj = cameras[i].projection;
			glm::mat4 view = cameras[i].view;

			depthShader.use();
			depthShader.setMat4("model", glm::value_ptr(modelX));
			depthShader.setMat4("view", glm::value_ptr(view));
			depthShader.setMat4("projection", glm::value_ptr(proj));

			for (auto& mesh : model.meshes) {
				glBindVertexArray(mesh.VAO);
				glDrawElements(GL_TRIANGLES,
					(GLsizei)mesh.indices.size(),
					GL_UNSIGNED_INT,
					0);
			}
		}
	}
	glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
	glBindFramebuffer(GL_FRAMEBUFFER, 0);
	glMemoryBarrier(GL_TEXTURE_FETCH_BARRIER_BIT);

#ifdef DEBUG
	glFinish();
	auto t1 = std::chrono::high_resolution_clock::now();

	auto t1_depth = std::chrono::high_resolution_clock::now();
	auto ms = std::chrono::duration<double, std::milli>(t1_depth - t0_depth).count();
	Log::Debug("[TIME] Depth rendering: " + std::to_string(ms) + " ms");
#endif

	const size_t vertexCount = model.meshes[0].positions.size();
	if (vertexCount == 0)
		return;

	glBindBufferBase(GL_SHADER_STORAGE_BUFFER, 0, model.meshes[0].VBO_positions);


	// 3) SSBO: vertex
#ifdef DEBUG
	glFinish();
	auto t0_ssbo = std::chrono::high_resolution_clock::now();
#endif

	// 5) SSBO: results
	glGenBuffers(1, &ssboVisibility);
	glBindBuffer(GL_SHADER_STORAGE_BUFFER, ssboVisibility);
	glBufferData(GL_SHADER_STORAGE_BUFFER, vertexCount * sizeof(int), nullptr, GL_DYNAMIC_COPY);
	glClearBufferData(GL_SHADER_STORAGE_BUFFER, GL_R32I, GL_RED_INTEGER, GL_INT, nullptr);
	glBindBufferBase(GL_SHADER_STORAGE_BUFFER, 3, ssboVisibility);

	glGenBuffers(1, &ssboMaxVis);
	glBindBuffer(GL_SHADER_STORAGE_BUFFER, ssboMaxVis);
	int zero = 0;
	glBufferData(GL_SHADER_STORAGE_BUFFER, sizeof(int), &zero, GL_DYNAMIC_COPY);
	glBindBufferBase(GL_SHADER_STORAGE_BUFFER, 4, ssboMaxVis);

	glGenBuffers(1, &ssboGSD);
	glBindBuffer(GL_SHADER_STORAGE_BUFFER, ssboGSD);
	glBufferData(GL_SHADER_STORAGE_BUFFER, vertexCount * sizeof(float), nullptr, GL_DYNAMIC_COPY);
	glBindBufferBase(GL_SHADER_STORAGE_BUFFER, 5, ssboGSD);

	glGenBuffers(1, &ssboMaxGSD);
	glBindBuffer(GL_SHADER_STORAGE_BUFFER, ssboMaxGSD);
	unsigned int zeroU = 0;
	glBufferData(GL_SHADER_STORAGE_BUFFER, sizeof(unsigned int), &zeroU, GL_DYNAMIC_COPY);
	glBindBufferBase(GL_SHADER_STORAGE_BUFFER, 7, ssboMaxGSD);

#ifdef DEBUG
	glFinish();
	auto t1_ssbo = std::chrono::high_resolution_clock::now();
	ms = std::chrono::duration<double, std::milli>(t1_ssbo - t0_ssbo).count();
	Log::Debug("[TIME] SSBO setup: " + std::to_string(ms) + " ms");
#endif DEBUG

	// 6) depth map as samplers
	GLuint groups = static_cast<GLuint>((vertexCount + 255) / 256);

#ifdef DEBUG
	auto t0_compute = std::chrono::high_resolution_clock::now();
#endif
	visibilityProgram.use();
	visibilityProgram.setUInt("vertexCount", vertexCount);
	visibilityProgram.setInt("cameraCount", cameras.size());

	glActiveTexture(GL_TEXTURE2);
	glBindTexture(GL_TEXTURE_2D_ARRAY, depthArrayTex);
	visibilityProgram.setInt("depthArray", 2); 

	// GSD
	visibilityProgram.setFloat("sensorSize", cameras[0].sensorSize); // TODO: Support fotogroups
	visibilityProgram.setFloat("focalLength", cameras[0].focalLength);
	visibilityProgram.setInt("imageWidth", cameras[0].imageWidth);

	// dispatch compute
	glDispatchCompute(groups, 1, 1);

#ifdef DEBUG
	glFinish();
	auto t1_compute = std::chrono::high_resolution_clock::now();
	ms = std::chrono::duration<double, std::milli>(t1_compute - t0_compute).count();
	Log::Debug("[TIME] Compute total: " + std::to_string(ms) + " ms");

	// 8) Coloring
	auto t0_read = std::chrono::high_resolution_clock::now();
#endif

	glMemoryBarrier(GL_SHADER_STORAGE_BARRIER_BIT | GL_BUFFER_UPDATE_BARRIER_BIT);
	analyzeDone = true;
	colorize(model);

	glMemoryBarrier(GL_SHADER_STORAGE_BARRIER_BIT | GL_BUFFER_UPDATE_BARRIER_BIT);

	glBindBuffer(GL_SHADER_STORAGE_BUFFER, ssboMaxVis);
	glGetBufferSubData(GL_SHADER_STORAGE_BUFFER, 0, sizeof(int), &maxVis);
	Log::Debug("MaxVis = " + std::to_string(maxVis));

	glBindBuffer(GL_SHADER_STORAGE_BUFFER, ssboMaxGSD);
	glGetBufferSubData(GL_SHADER_STORAGE_BUFFER, 0, sizeof(unsigned int), &maxGSDTemp);
	maxGSD = maxGSDTemp / 1e6f * 100.f; // 1e6 to convert to m/pixel and later 100.f for cm/pixel
	Log::Debug("MaxGSD = " + std::to_string(maxGSD));

#ifdef DEBUG
	glFinish();
	auto t1_read = std::chrono::high_resolution_clock::now();
	ms = std::chrono::duration<double, std::milli>(t1_read - t0_read).count();
	Log::Debug("[TIME] Read + colorize: " + std::to_string(ms) + " ms");
#endif

	// 9) cleanup
	glDeleteBuffers(1, &ssboPV);
	glDeleteBuffers(1, &ssboCamPos);
	glDeleteTextures(1, &depthArrayTex);
	glDeleteFramebuffers(1, &depthFBO);
	depthArrayTex = 0;
	depthFBO = 0;

#ifdef DEBUG
	auto t1_total = std::chrono::high_resolution_clock::now();
	ms = std::chrono::duration<double, std::milli>(t1_total - t0_total).count();
	Log::Debug("[TIME] TOTAL analyze(): " + std::to_string(ms) + " ms");
#endif
}

void CameraCoverageAnalyzer::colorize(Model& model) {
	if (!analyzeDone) {
		return;
	}

	// Mode 0 = Visibility, 1 = GSD
	const size_t vertexCount = model.meshes[0].positions.size();
	colorizeProgram.use();
	colorizeProgram.setUInt("vertexCount", vertexCount);
	colorizeProgram.setInt("mode", mode);
	glBindBufferBase(GL_SHADER_STORAGE_BUFFER, 1, model.meshes[0].VBO_colors);
	glBindBufferBase(GL_SHADER_STORAGE_BUFFER, 3, ssboVisibility);
	glBindBufferBase(GL_SHADER_STORAGE_BUFFER, 4, ssboMaxVis);
	glBindBufferBase(GL_SHADER_STORAGE_BUFFER, 5, ssboGSD);
	glBindBufferBase(GL_SHADER_STORAGE_BUFFER, 7, ssboMaxGSD);

	GLuint groups = static_cast<GLuint>((vertexCount + 511) / 512);
	glDispatchCompute(groups, 1, 1);
	glMemoryBarrier(GL_SHADER_STORAGE_BARRIER_BIT | GL_VERTEX_ATTRIB_ARRAY_BARRIER_BIT);
}