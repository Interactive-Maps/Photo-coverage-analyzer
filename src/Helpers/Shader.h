#pragma once


#include <string>
#include <fstream>
#include <sstream>
#include <iostream>

#include <glad/glad.h>
#include <glm/glm.hpp>

class Shader {
public:
	unsigned int ID;

	Shader();
	~Shader();

	Shader(const Shader&) = delete;
	Shader& operator=(const Shader&) = delete;

	Shader(Shader&& other) noexcept;
	Shader& operator=(Shader&& other) noexcept;

	//bool addShaderFromFile(GLuint type, const std::string& path);
	bool addShaderFromSource(GLuint type, const std::string& source);

	bool link();

	void use() const;

	void setBool(const std::string& name, bool value) const;
	void setInt(const std::string& name, int value) const;
	void setUInt(const std::string& name, unsigned int value) const;
	void setFloat(const std::string& name, float value) const;

	void setMat4(const std::string& name, GLfloat* value) const;

	void setVec3(const std::string& name, glm::vec3 value) const;

	//std::string loadFile(const std::string& path);

private:
	std::vector<GLuint> attachedShaders;
};