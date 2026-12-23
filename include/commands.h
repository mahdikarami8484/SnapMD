#pragma once

#include <string>
#include <vector>
#include <filesystem>
#include "cli_parser.h"
#include "workspace_manager.h"
#include "executor.h"
#include "hardware_config.h"
#include "config_loader.h"
#include "output_scanner.h"
#include "plot_generator.h"
#include "logger.h"

namespace fs = std::filesystem;

class Commands {
private:
    static std::string toLower(const std::string& s);
    static fs::path resolveRoot(const ParsedCommand& cmd);
    static HardwareConfig buildHardwareConfig(const ParsedCommand& cmd, const SnapMDConfig& config);
    static int executeInput(const ParsedCommand& cmd, const SnapMDConfig& config,
                            const fs::path& inputPath);

public:
    static int init(const ParsedCommand& cmd, const SnapMDConfig& config);
    static int create(const ParsedCommand& cmd, const SnapMDConfig& config);
    static int plot(const ParsedCommand& cmd, const SnapMDConfig& config);
    static int run(const ParsedCommand& cmd, const SnapMDConfig& config);
    static int rerun(const ParsedCommand& cmd, const SnapMDConfig& config);
    static int list(const ParsedCommand& cmd, const SnapMDConfig& config);
    static int restore(const ParsedCommand& cmd, const SnapMDConfig& config);
};