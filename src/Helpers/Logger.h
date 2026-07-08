#pragma once
#include <string>
#include <glm/vec3.hpp>

namespace Log {
	void Info(const std::string& msg);
	void Info(const std::string& name, const glm::dvec3& v);
	void Debug(const std::string& msg);
	void Error(const std::string& msg);
}