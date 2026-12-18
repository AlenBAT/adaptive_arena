#pragma once
#include <filesystem>

class AppPaths {
public:
    static std::filesystem::path exeDir();
    static std::filesystem::path configFile();
    static std::filesystem::path dataDir();
    static std::filesystem::path fontFile();
};
