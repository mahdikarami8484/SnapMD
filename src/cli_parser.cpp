#include "cli_parser.h"
#include "logger.h"

#include <algorithm>
#include <cctype>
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
           token == "--to";
}

bool isBoolOption(const std::string& token) {
    return token == "-cpu" || token == "--cpu";
}

std::string canonicalFlag(const std::string& token) {
    if (token == "-in" || token == "--input") return "in";
    if (token == "-np" || token == "--np") return "np";
    if (token == "-neigh" || token == "--neigh") return "neigh";
    if (token == "-lmp" || token == "--lmp") return "lmp";
    if (token == "-dir" || token == "--dir") return "dir";
    if (token == "-gpu" || token == "--gpu") return "gpu";
    if (token == "--to") return "to";
    if (token == "-cpu" || token == "--cpu") return "cpu";
    return std::string();
}

void validateInteger(const std::string& value, const std::string& option) {
    if (value.empty()) {
        throw std::runtime_error("Missing value for option: " + option);
    }
    for (char c : value) {
        if (!std::isdigit(static_cast<unsigned char>(c))) {
            throw std::runtime_error("Invalid integer for option " + option + ": " + value);
        }
    }
}

void validateYesNo(const std::string& value) {
    std::string lowered;
    for (char c : value) {
        lowered += static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    }
    if (lowered != "yes" && lowered != "no") {
        throw std::runtime_error("Invalid boolean for --neigh (expected yes|no): " + value);
    }
}

const std::vector<std::string>& knownCommands() {
    static const std::vector<std::string> cmds = {
        "init", "create", "run", "rerun", "list", "ls", "restore", "checkout", "help"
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
            cmd.flags["cpu"] = "true";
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
    std::cout << "SnapMD - Facilitating the Management of Molecular Dynamics Simulation Runs\n";
    std::cout << "\nUsage: snapmd <command> [options]\n";
    std::cout << "\nCommands:\n";
    std::cout << "  init | create        Initialize the .snapmd/runs workspace\n";
    std::cout << "  run                  Create a snapshot of an input script and execute it\n";
    std::cout << "  rerun                Re-execute a previous run (latest run if no ID given)\n";
    std::cout << "  list | ls            List saved runs\n";
    std::cout << "  restore | checkout   Restore the input script of a run\n";
    std::cout << "  help                 Show this help\n";
    std::cout << "\nGlobal flags:\n";
    std::cout << "  -v, --verbose        Show debug logs\n";
    std::cout << "\nOptions:\n";
    std::cout << "  -in <file>, --input <file>   Input LAMMPS script (required for run)\n";
    std::cout << "  --cpu                        Use CPU (default)\n";
    std::cout << "  --gpu <count>                Use GPU with <count> devices\n";
    std::cout << "  --np <ranks>                 Number of MPI cores (default: 1)\n";
    std::cout << "  --neigh <yes|no>            GPU neighbor list flag (default: yes)\n";
    std::cout << "  --lmp <path>                 Custom LAMMPS binary path (default: lmp)\n";
    std::cout << "  --dir <path>                 Workspace root directory (default: current directory)\n";
    std::cout << "  --to <filename>              Target file name for restore\n";
    std::cout << "\nExamples:\n";
    std::cout << "  snapmd init\n";
    std::cout << "  snapmd create --dir \"/path/to/project\"\n";
    std::cout << "  snapmd run -in in.argon --gpu 1 --np 4 --neigh yes\n";
    std::cout << "  snapmd rerun run_002\n";
    std::cout << "  snapmd list\n";
    std::cout << "  snapmd restore run_001\n";
    std::cout << "  snapmd checkout run_001 --to in.recovered\n";
}
