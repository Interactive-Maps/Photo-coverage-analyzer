#pragma once

#include <vector>
#include <array>
#include "Camera.h"
#include "Helpers/Shader.h"

class CamerasGroup {
public:
	CamerasGroup(const std::vector<Camera>& cams = {})
		: cameras(cams)
	{
		glGenVertexArrays(1, &VAO);
		glGenBuffers(1, &VBO);

		glBindVertexArray(VAO);
		glBindBuffer(GL_ARRAY_BUFFER, VBO);

		size_t totalVerts = cameras.size() * 24;

		glEnableVertexAttribArray(0);
		glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(glm::vec3), (void*)0);

		glBindVertexArray(0);

		std::vector<glm::vec3> allLines;
		allLines.reserve(cameras.size() * 24);

		for (auto& cam : cameras) {
			auto corners = GetFrustumCorners(cam);
			auto lines = BuildLines(corners);
			allLines.insert(allLines.end(), lines.begin(), lines.end());
		}

		glBufferData(GL_ARRAY_BUFFER, allLines.size() * sizeof(glm::vec3), allLines.data(), GL_STATIC_DRAW);
		glBindBuffer(GL_ARRAY_BUFFER, 0);

		vertexCount = allLines.size();
	}

	CamerasGroup(const CamerasGroup&) = delete;
	CamerasGroup& operator=(const CamerasGroup&) = delete;

	void Draw(Shader& shader) {
		if (vertexCount == 0) return;

		shader.setVec3("color", glm::vec3(1, 0, 0));
		glBindVertexArray(VAO);
		glDrawArrays(GL_LINES, 0, vertexCount);
	}

	~CamerasGroup() {
		if (VAO) glDeleteVertexArrays(1, &VAO);
		if (VBO) glDeleteBuffers(1, &VBO);
	}

	const std::vector<Camera> cameras;
private:
	GLuint VAO = 0;
	GLuint VBO = 0;
	size_t vertexCount = 0;


	static std::array<glm::vec3, 24> BuildLines(const std::vector<glm::vec3>& corners) {
		return {
			// near plane
			corners[0], corners[1],
			corners[1], corners[3],
			corners[3], corners[2],
			corners[2], corners[0],

			// far plane
			corners[4], corners[5],
			corners[5], corners[7],
			corners[7], corners[6],
			corners[6], corners[4],

			// near -> far
			corners[0], corners[4],
			corners[1], corners[5],
			corners[2], corners[6],
			corners[3], corners[7]
		};
	}

	static std::vector<glm::vec3> GetFrustumCorners(const Camera& cam) {
		glm::mat4 proj = cam.projection;

		float n = 0.1f;
		float f = 1.0f;

		proj[2][2] = -(f + n) / (f - n);
		proj[3][2] = -(2.0f * f * n) / (f - n);

		glm::mat4 inv = glm::inverse(proj * cam.view);

		std::vector<glm::vec3> corners;
		corners.reserve(8);

		for (int x = 0; x < 2; x++)
			for (int y = 0; y < 2; y++)
				for (int z = 0; z < 2; z++) {
					glm::vec4 p = inv * glm::vec4(
						2.0f * x - 1.0f,
						2.0f * y - 1.0f,
						2.0f * z - 1.0f,
						1.0f
					);
					p /= p.w;
					corners.push_back(glm::vec3(p));
				}

		return corners;
	}
};
