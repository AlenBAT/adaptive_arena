#include "AppPaths.h"

#ifdef _WIN32
#define NOMINMAX
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#endif

namespace fs = std::filesystem;

fs::path AppPaths::exeDir() {
#ifdef _WIN32
    wchar_t buffer[MAX_PATH];
    DWORD len = GetModuleFileNameW(nullptr, buffer, MAX_PATH);
    if (len > 0 && len < MAX_PATH) {
        return fs::path(buffer).parent_path();
    }
#endif
    return fs::current_path();
}

fs::path AppPaths::configFile() {
    return exeDir() / "config" / "config.txt";
}

fs::path AppPaths::dataDir() {
    fs::path dir = exeDir() / "data";
    std::error_code ec;
    fs::create_directories(dir, ec);
    return dir;
}

fs::path AppPaths::fontFile() {
    fs::path fontsDir = exeDir() / "assets" / "fonts";
    std::error_code ec;
    if (fs::is_directory(fontsDir, ec)) {
        for (const auto& entry : fs::directory_iterator(fontsDir, ec)) {
            if (entry.path().extension() == ".ttf" || entry.path().extension() == ".TTF") {
                return entry.path();
            }
        }
    }
    return fs::path("C:/Windows/Fonts/arial.ttf");
}
