#pragma once
#include "ICameraLoader.h"
#include <vector>
#include <string>

class PluginManager {
public:
    void LoadPlugins(const std::string& folder);
    std::vector<ICameraLoader*> loaders;
};
