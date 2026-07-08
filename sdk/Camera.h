#pragma once

#include<glm/mat4x4.hpp>
#include<glm/vec3.hpp>

class Camera {
public:
	glm::mat4 view;
	glm::vec3 position;
	glm::mat4 projection;

	float sensorSize;
	float focalLength;
	int   imageWidth;

	Camera(const glm::mat4& view, const glm::vec3& position, const glm::mat4& projection, float sensorSize, float focalLength, int imageWidth)
		: view(view), position(position), projection(projection), sensorSize(sensorSize), focalLength(focalLength), imageWidth(imageWidth) {};
};