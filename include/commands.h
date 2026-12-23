#pragma once

#include <string>
#include <vector>
#include <filesystem>
#include "cli_parser.h"
#include "workspace_manager.h"
#include "executor.h"
#include "hardware_config.h"
#include "logger.h"

namespace fs = std::filesystem;

class Commands {
private:
    static std::string toLower(const std::string& s);
    static fs::path resolveRoot(const ParsedCommand& cmd);
    static HardwareConfig buildHardwareConfig(const ParsedCommand& cmd);
    static int executeInput(const ParsedCommand& cmd, const fs::path& inputPath);

public:
    static int init(const ParsedCommand& cmd);
    static int run(const ParsedCommand& cmd);
    static int rerun(const ParsedCommand& cmd);
    static int list(const ParsedCommand& cmd);
    static int restore(const ParsedCommand& cmd);
};