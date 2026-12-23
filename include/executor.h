#pragma once

#include "hardware_config.h"
#include "workspace_manager.h"
#include <filesystem>
#include <string>

struct RunResult {
    bool success;
    int exitCode;
    double executionTime; // in seconds
    std::string commandExecuted;
};


class Executor {
public:
    Executor() = default;
    RunResult executeRun(const HardwareConfig& hwConfig, const RunInfo& runInfo) const;
    int runInDirectory(const std::string& command, const std::filesystem::path& directory) const;

private:
    void writeMetadata(const RunInfo& runInfo, const RunResult& result) const;
};