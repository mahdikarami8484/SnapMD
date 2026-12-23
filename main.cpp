#include "cli_parser.h"
#include "commands.h"
#include "logger.h"
#include "router.h"
#include <exception>
#include <filesystem>
#include <string>

int main(int argc, char** argv) {
    ParsedCommand cmd;
    try {
        cmd = CLIParser::parse(argc, argv);
    } catch (const std::exception& e) {
        Logger::error(std::string("Error: ") + e.what());
        return 1;
    }

    SnapMDConfig config;
    try {
        if (!cmd.help && cmd.command != "help" && cmd.command != "init") {
            const auto directory = cmd.flags.find("dir");
            const std::filesystem::path root =
                directory != cmd.flags.end() ? std::filesystem::path(directory->second)
                                             : std::filesystem::current_path();
            const std::filesystem::path configPath = root / ".snapmd" / "snapmd.yml";
            if (ConfigLoader::exists(configPath)) {
                config = ConfigLoader::loadFromFile(configPath);
            }
        }
        ConfigLoader::applyLogging(config);
    } catch (const std::exception& e) {
        Logger::error(std::string("Configuration error: ") + e.what());
        return 1;
    }

    if (cmd.verbose) {
        Logger::setLevel(LogLevel::DEBUG);
    }

    Router router;
    router.registerCommand("init", Commands::init);
    router.registerCommand("create", Commands::create);
    router.registerCommand("run", Commands::run);
    router.registerCommand("rerun", Commands::rerun);
    router.registerCommand("plot", Commands::plot);
    router.registerCommand("list", Commands::list);
    router.registerCommand("restore", Commands::restore);

    router.registerAlias("ls", "list");
    router.registerAlias("checkout", "restore");

    try {
        return router.dispatch(cmd, config);
    } catch (const std::exception& e) {
        Logger::error(std::string("Error: ") + e.what());
        return 1;
    }
}