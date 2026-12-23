#pragma once

#include <map>
#include <string>
#include <vector>

// ParsedCommand holds the result of parsing command line arguments.
struct ParsedCommand {
    std::string command;
    std::vector<std::string> args;
    std::map<std::string, std::string> flags;
    bool verbose = false;
    bool help = false;
};

// Parser for the SnapMD command line interface.
class CLIParser {
public:
    static ParsedCommand parse(int argc, char* argv[]);
    static ParsedCommand parse(const std::vector<std::string>& args);
    static void printUsage();
};