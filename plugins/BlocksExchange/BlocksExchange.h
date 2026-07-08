#pragma once
#include "Camera.h"

#include <tinyxml2.h>

#include "ICameraLoader.h"

class BlocksExchangeLoader : public ICameraLoader {
public:
	const char* GetFormatName() const override;

	const char* GetFileTypeWildcard() const override;

	std::vector<Camera> Load(const std::string& path, const glm::dvec3& center) override;
};

#ifdef WIN32
extern "C" __declspec(dllexport)
ICameraLoader* CreateCameraLoader() {
	return new BlocksExchangeLoader();
}
#else
extern "C" ICameraLoader* CreateCameraLoader();
#endif