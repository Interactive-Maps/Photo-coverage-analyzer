#pragma once
#include <string>
#include <vector>
#include "Camera.h"

class ICameraLoader {
public:
    virtual ~ICameraLoader() = default;

    virtual const char* GetFormatName() const = 0;
    virtual const char* GetFileTypeWildcard() const = 0;
    virtual std::vector<Camera> Load(const std::string& path, const glm::dvec3& center) = 0;
};
