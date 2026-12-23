#pragma once

#include "cli_parser.h"
#include "config_loader.h"
#include <functional>
#include <string>
#include <unordered_map>

class Router {
public:
    using Handler = std::function<int(const ParsedCommand&, const SnapMDConfig&)>;

    void registerCommand(const std::string& name, Handler handler);
    void registerAlias(const std::string& alias, const std::string& targetName);

    int dispatch(const ParsedCommand& cmd, const SnapMDConfig& config) const;

private:
    std::unordered_map<std::string, Handler> _handlers;
    std::unordered_map<std::string, std::string> _aliases;
};