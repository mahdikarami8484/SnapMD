#include "router.h"
#include "logger.h"

void Router::registerCommand(const std::string& name, Handler handler) {
    _handlers[name] = std::move(handler);
}

void Router::registerAlias(const std::string& alias, const std::string& targetName) {
    _aliases[alias] = targetName;
}

int Router::dispatch(const ParsedCommand& cmd) const {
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

    return it->second(cmd);
}