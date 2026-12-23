#include "cli_parser.h"
#include "commands.h"
#include "logger.h"
#include "router.h"
#include <exception>
#include <string>

int main(int argc, char** argv) {
    Logger::enableColors(true);
    ParsedCommand cmd;
    try {
        cmd = CLIParser::parse(argc, argv);
    } catch (const std::exception& e) {
        Logger::error(std::string("Error: ") + e.what());
        return 1;
    }

    if (cmd.verbose) {
        Logger::setLevel(LogLevel::DEBUG);
    }

    Router router;
    router.registerCommand("init", Commands::init);
    router.registerCommand("run", Commands::run);
    router.registerCommand("rerun", Commands::rerun);
    router.registerCommand("list", Commands::list);
    router.registerCommand("restore", Commands::restore);

    router.registerAlias("create", "init");
    router.registerAlias("ls", "list");
    router.registerAlias("checkout", "restore");

    try {
        return router.dispatch(cmd);
    } catch (const std::exception& e) {
        Logger::error(std::string("Error: ") + e.what());
        return 1;
    }
}