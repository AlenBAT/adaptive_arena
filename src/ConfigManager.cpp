#include "ConfigManager.h"
#include <fstream>

static std::string trim(const std::string& s) {
    const char* spaces = " \t\r\n";
    size_t first = s.find_first_not_of(spaces);
    if (first == std::string::npos) return "";
    size_t last = s.find_last_not_of(spaces);
    return s.substr(first, last - first + 1);
}

bool ConfigManager::load(const std::string& path) {
    values.clear();
    std::ifstream file(path);
    if (!file.is_open()) return false;

    std::string line;
    while (std::getline(file, line)) {
        line = trim(line);
        if (line.empty() || line[0] == '#') continue;
        size_t eq = line.find('=');
        if (eq == std::string::npos) continue;
        values[trim(line.substr(0, eq))] = trim(line.substr(eq + 1));
    }
    return true;
}

double ConfigManager::getDouble(const std::string& key, double def) const {
    auto it = values.find(key);
    if (it == values.end()) return def;
    try {
        return std::stod(it->second);
    } catch (...) {
        return def;
    }
}

int ConfigManager::getInt(const std::string& key, int def) const {
    return static_cast<int>(getDouble(key, def));
}
