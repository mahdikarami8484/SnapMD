#pragma once

#include "hardware_config.h"
#include "workspace_manager.h"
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

private:
    void writeMetadata(const RunInfo& runInfo, const RunResult& result) const;
};