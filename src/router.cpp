#include "router.h"
#include "logger.h"
#include "workspace_manager.h"
#include <filesystem>
#include <utility>

void Router::registerCommand(const std::string& name, Handler handler) {
    _handlers[name] = std::move(handler);
}

void Router::registerAlias(const std::string& alias, const std::string& targetName) {
    _aliases[alias] = targetName;
}

int Router::dispatch(const ParsedCommand& cmd, const SnapMDConfig& config) const {
    if (cmd.help || cmd.command == "help" || cmd.command.empty()) {
        CLIParser::printUsage();
        return 0;
    }

    std::string resolved = cmd.command;
    if (auto aliasIt = _aliases.find(resolved); aliasIt != _aliases.end()) {
        resolved = aliasIt->second;
    }

    auto it = _handlers.find(resolved);
    if (it == _handlers.end()) {
        Logger::error("Unknown command: " + cmd.command);
        CLIParser::printUsage();
        return 1;
    }

    if (resolved == "run" || resolved == "rerun" ||
        resolved == "plot" || resolved == "list" || resolved == "restore") {
        const auto directory = cmd.flags.find("dir");
        const std::filesystem::path root =
            directory != cmd.flags.end() ? std::filesystem::path(directory->second)
                                         : std::filesystem::current_path();
        if (!WorkspaceManager(root).isInitialized()) {
            Logger::error("Workspace is not initialized. Run 'snapmd init' first.");
            return 1;
        }
    }

    return it->second(cmd, config);
}