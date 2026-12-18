#pragma once
#include <map>
#include <string>

class ConfigManager {
public:
    bool load(const std::string& path);
    double getDouble(const std::string& key, double def) const;
    int getInt(const std::string& key, int def) const;

private:
    std::map<std::string, std::string> values;
};
