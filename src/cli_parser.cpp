#include "cli_parser.h"
#include "logger.h"

#include <algorithm>
#include <charconv>
#include <cctype>
#include <cstddef>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

namespace {

bool isValueOption(const std::string& token) {
    return token == "-in" || token == "--input" ||
           token == "-np" || token == "--np" ||
           token == "-neigh" || token == "--neigh" ||
           token == "-lmp" || token == "--lmp" ||
           token == "-dir" || token == "--dir" ||
           token == "-gpu" || token == "--gpu" ||
           token == "--backend" ||
           token == "--to" ||
           token == "--run" ||
           token == "--scripts";
}

bool isBoolOption(const std::string& token) {
    return token == "-cpu" || token == "--cpu" || token == "--force";
}

std::string canonicalFlag(const std::string& token) {
    if (token == "-in" || token == "--input") return "in";
    if (token == "-np" || token == "--np") return "np";
    if (token == "-neigh" || token == "--neigh") return "neigh";
    if (token == "-lmp" || token == "--lmp") return "lmp";
    if (token == "-dir" || token == "--dir") return "dir";
    if (token == "-gpu" || token == "--gpu") return "gpu";
    if (token == "--backend") return "backend";
    if (token == "--to") return "to";
    if (token == "--run") return "run";
    if (token == "-cpu" || token == "--cpu") return "cpu";
    if (token == "--force") return "force";
    if(token == "--scripts") return "scripts";
    return std::string();
}

void validateInteger(const std::string& value, const std::string& option) {
    int parsed = 0;
    const auto result = std::from_chars(value.data(), value.data() + value.size(), parsed);
    if (value.empty() || result.ec != std::errc{} ||
        result.ptr != value.data() + value.size() || parsed <= 0) {
        throw std::runtime_error("Invalid positive integer for option " + option + ": " + value);
    }
}

void validateYesNo(const std::string& value) {
    std::string lowered;
    for (char c : value) {
        lowered += static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    }
    if (lowered != "yes" && lowered != "no" &&
        lowered != "true" && lowered != "false") {
        throw std::runtime_error("Invalid boolean for --neigh (expected yes|no): " + value);
    }
}

const std::vector<std::string>& knownCommands() {
    static const std::vector<std::string> cmds = {
        "init", "create", "run", "rerun", "plot", "list", "ls", "restore", "checkout", "help"
    };
    return cmds;
}

} // namespace

ParsedCommand CLIParser::parse(const std::vector<std::string>& args) {
    ParsedCommand cmd;

    for (size_t i = 1; i < args.size(); ++i) {
        const std::string& token = args[i];

        if (token == "-v" || token == "--verbose") {
            cmd.verbose = true;
            continue;
        }
        if (token == "-h" || token == "--help") {
            cmd.help = true;
            continue;
        }
        if (isValueOption(token)) {
            if (i + 1 >= args.size()) {
                throw std::runtime_error("Missing value for option: " + token);
            }
            cmd.flags[canonicalFlag(token)] = args[++i];
            continue;
        }
        if (isBoolOption(token)) {
            cmd.flags[token == "--force" ? "force" : "cpu"] = "true";
            continue;
        }
        if (token.rfind("-", 0) == 0) {
            throw std::runtime_error("Unknown option: " + token);
        }

        if (cmd.command.empty()) {
            cmd.command = token;
        } else {
            cmd.args.push_back(token);
        }
    }

    if (cmd.command.empty() && !cmd.help) {
        throw std::runtime_error("Missing command");
    }
    if (!cmd.help) {
        if (std::find(knownCommands().begin(), knownCommands().end(), cmd.command) == knownCommands().end()) {
            throw std::runtime_error("Unknown command: " + cmd.command);
        }
    }

    for (const auto& kv : cmd.flags) {
        if (kv.first == "np" || kv.first == "gpu") {
            validateInteger(kv.second, "--" + kv.first);
        } else if (kv.first == "neigh") {
            validateYesNo(kv.second);
        } else if (kv.first == "backend") {
            std::string backend = kv.second;
            std::transform(backend.begin(), backend.end(), backend.begin(),
                           [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
            if (backend != "cpu" && backend != "gpu") {
                throw std::runtime_error("Invalid value for --backend (expected cpu|gpu): " +
                                         kv.second);
            }
        }
    }

    Logger::debug("Parsed command: " + (cmd.command.empty() ? "(help)" : cmd.command));
    return cmd;
}

ParsedCommand CLIParser::parse(int argc, char* argv[]) {
    std::vector<std::string> args;
    args.reserve(static_cast<size_t>(argc));
    for (int i = 0; i < argc; ++i) {
        args.push_back(argv[i]);
    }
    return parse(args);
}

void CLIParser::printUsage() {
    Logger::raw("SnapMD - Facilitating the Management of Molecular Dynamics Simulation Runs\n", true);
Logger::raw(
        "\nUsage: snapmd <command> [options]\n"
        "\nCommands:\n"
        "  init [--dir <path>]  Initialize .snapmd/runs and create snapmd.yml (once)\n"
        "  create <name|path>   Scaffold with in.lj_sample; [--dir <parent>] [--force]\n"
        "  run                  Create a snapshot of an input script and execute it\n"
        "  rerun                Re-execute a previous run (latest run if no ID given)\n"
        "  plot [run_id]        Generate and run plots for a saved run (default: latest)\n"
        "  list | ls            List saved runs\n"
        "  restore | checkout   Restore the input script of a run\n"
        "  help                 Show this help\n"
        "\nGlobal flags:\n"
        "  -v, --verbose        Show debug logs\n"
        "\nOptions:\n"
        "  -in <file>, --input <file>   Input LAMMPS script (required for run)\n"
        "  --cpu                        Use CPU (default)\n"
        "  --backend <cpu|gpu>          Select compute backend\n"
        "  --gpu <count>                Use GPU with <count> devices\n"
        "  --np <ranks>                 Number of MPI ranks (default: 4)\n"
        "  --neigh <yes|no>            GPU neighbor list flag (default: yes)\n"
        "  --lmp <path>                 Custom LAMMPS binary path (default: lmp)\n"
        "  --dir <path>                 Workspace root directory (default: current directory)\n"
        "  --to <filename>              Target file name for restore\n"
        "  --run <run_id>               Select a run for plot\n"
        "  --scripts <dir>              Custom directory of Python plot scripts\n"
        "\nExamples:\n"
        "  snapmd init\n"
        "  snapmd create lj-project --dir \"/path/to/projects\"\n"
        "  snapmd create /path/to/project --force\n"
        "  snapmd run -in in.argon --gpu 1 --np 4 --neigh yes\n"
        "  snapmd rerun run_002\n"
        "  snapmd plot run_002\n"
        "  snapmd plot run_002 --scripts ./scripts\n"
        "  snapmd list\n"
        "  snapmd restore run_001\n"
        "  snapmd checkout run_001 --to in.recovered\n"
    );
}
