#pragma once

#include <map>
#include <string>
#include <vector>

// ParsedCommand holds the result of parsing command line arguments.
struct ParsedCommand {
    std::string command;                          // command name (init, run, rerun, list, restore, help)
    std::vector<std::string> args;                // positional arguments
    std::map<std::string, std::string> flags;    // option name -> value (canonical names)
    bool verbose = false;                        // -v / --verbose
    bool help = false;                           // -h / --help
};

// Parser for the SnapMD command line interface.
class CLIParser {
public:
    static ParsedCommand parse(int argc, char* argv[]);
    static ParsedCommand parse(const std::vector<std::string>& args);
    static void printUsage();
};
