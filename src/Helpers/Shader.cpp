#include "Shader.h"

Shader::Shader() : ID(0) {}

Shader::~Shader() {
	if (ID != 0) glDeleteProgram(ID);
	ID = 0;
}

Shader::Shader(Shader&& other) noexcept : ID(std::exchange(other.ID, 0)) {}

Shader& Shader::operator=(Shader&& other) noexcept {
	if (this != &other) {
		if (ID != 0)
			glDeleteProgram(ID);

		ID = other.ID;
		other.ID = 0;
	}
	return *this;
}

//std::string Shader::loadFile(const std::string& path) {
//	std::ifstream file(path);
//	if (!file.is_open()) {
//		std::cerr << "ERROR: Cannot open shader file: " << path << "\n";
//		return "";
//	}
//	std::stringstream ss;
//	ss << file.rdbuf();
//	return ss.str();
//}

//bool Shader::addShaderFromFile(GLuint type, const std::string& path) {
//	std::string code = loadFile(path);
//	if (code.empty()) return false;
//	return addShaderFromSource(type, code);
//}

bool Shader::addShaderFromSource(GLuint type, const std::string& source) {
	if (ID == 0)
		ID = glCreateProgram();

	GLuint shader = glCreateShader(type);
	const char* src = source.c_str();
	glShaderSource(shader, 1, &src, nullptr);
	glCompileShader(shader);

	GLint success;
	glGetShaderiv(shader, GL_COMPILE_STATUS, &success);

	if (!success) {
		char log[1024];
		glGetShaderInfoLog(shader, 1024, nullptr, log);
		std::cerr << "ERROR: Shader compilation failed:\n" << log << "\n";
		glDeleteShader(shader);
		return false;
	}

	glAttachShader(ID, shader);
	attachedShaders.push_back(shader);
	return true;
}

bool Shader::link() {
	if (ID == 0)
		ID = glCreateProgram();

	glLinkProgram(ID);

	GLint success;
	glGetProgramiv(ID, GL_LINK_STATUS, &success);

	if (!success) {
		char log[1024];
		glGetProgramInfoLog(ID, 1024, nullptr, log);
		std::cerr << "ERROR: Shader linking failed:\n" << log << "\n";
		return false;
	}

	for (GLuint s : attachedShaders)
		glDeleteShader(s);

	attachedShaders.clear();
	return true;
}

void Shader::use() const {
	glUseProgram(ID);
}

void Shader::setBool(const std::string& name, bool value) const {
	glUniform1i(glGetUniformLocation(ID, name.c_str()), (int)value);
}
void Shader::setInt(const std::string& name, int value) const {
	glUniform1i(glGetUniformLocation(ID, name.c_str()), value);
}
void Shader::setUInt(const std::string& name, unsigned int value) const {
	glUniform1ui(glGetUniformLocation(ID, name.c_str()), value);
}
void Shader::setFloat(const std::string& name, float value) const {
	glUniform1f(glGetUniformLocation(ID, name.c_str()), value);
}

void Shader::setMat4(const std::string& name, GLfloat* value) const {
	glUniformMatrix4fv(glGetUniformLocation(ID, name.c_str()), 1, GL_FALSE, value);
}

void Shader::setVec3(const std::string& name, glm::vec3 value) const {
	glUniform3f(glGetUniformLocation(ID, name.c_str()), value.x, value.y, value.z);
}