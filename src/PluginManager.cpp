#include "PluginManager.h"
#include <windows.h>
#include <filesystem>

void PluginManager::LoadPlugins(const std::string& folder) {
    for (auto& entry : std::filesystem::directory_iterator(folder)) {
        if (entry.path().extension() == ".dll") {
            HMODULE lib = LoadLibraryA(entry.path().string().c_str());
            if (!lib) continue;

            auto createFn = (ICameraLoader * (*)())GetProcAddress(lib, "CreateCameraLoader");
            if (!createFn) continue;

            loaders.push_back(createFn());
        }
    }
}
