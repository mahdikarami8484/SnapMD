#pragma once

#include "hardware_config.h"
#include "logger.h"
#include <filesystem>
#include <string>

struct SnapMDConfig {
    HardwareConfig hardware;
    LogLevel logLevel = LogLevel::INFO;
    bool logColors = true;
};

class ConfigLoader {
public:
    static SnapMDConfig loadFromFile(const std::filesystem::path& filePath);
    static void applyLogging(const SnapMDConfig& config);
    static bool exists(const std::filesystem::path& filePath);
    static bool createDefault(const std::filesystem::path& filePath, bool overwrite = false);
};