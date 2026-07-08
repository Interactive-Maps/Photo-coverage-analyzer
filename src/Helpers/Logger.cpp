#include "Logger.h"
#include <wx/log.h>

void Log::Info(const std::string& msg) {
	wxLogInfo("Info: %s", msg);
}

void Log::Info(const std::string& name, const glm::dvec3& v) {
	Log::Info(name + ": " + std::to_string(v.x) + ", "
		+ std::to_string(v.y) + ", "
		+ std::to_string(v.z));
}

void Log::Debug(const std::string& msg) {
	wxLogDebug("Debug: %s", msg);
}

void Log::Error(const std::string& msg) {
	wxLogError("%s", msg);
}