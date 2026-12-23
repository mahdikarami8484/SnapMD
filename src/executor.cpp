#include "executor.h"
#include "logger.h"
#include <array>
#include <chrono>
#include <cstdio>
#include <ctime>
#include <filesystem>
#include <fstream>
#include <iostream>
#ifdef _WIN32
#include <process.h>
#else
#include <sys/wait.h>
#endif

namespace fs = std::filesystem;

namespace {

class WorkingDirectoryGuard {
public:
    explicit WorkingDirectoryGuard(const fs::path& directory)
        : _original(fs::current_path()) {
        fs::current_path(directory);
    }

    ~WorkingDirectoryGuard() {
        std::error_code ec;
        fs::current_path(_original, ec);
        if (ec) {
            Logger::error("Failed to restore working directory: " + ec.message());
        }
    }

    WorkingDirectoryGuard(const WorkingDirectoryGuard&) = delete;
    WorkingDirectoryGuard& operator=(const WorkingDirectoryGuard&) = delete;

private:
    fs::path _original;
};

}

RunResult Executor::executeRun(const HardwareConfig &hwConfig, const RunInfo &runInfo) const
{
    RunResult result{};
    std::string inputFileName = runInfo.inputScript.filename().string();
    std::string baseCmd = hwConfig.buildExecutionCommand(inputFileName);
    std::string fullCmd = baseCmd + " 2>&1";
    result.commandExecuted = baseCmd;

    WorkingDirectoryGuard workingDirectory(runInfo.runDirectory);

    Logger::info("Starting " + runInfo.runId + "...");
    Logger::info("Directory: " + runInfo.runDirectory.string());
    Logger::info("Command: " + baseCmd);
    Logger::info("--------------------------------------------------");

    auto startTime = std::chrono::steady_clock::now();

    FILE* pipe =
    #ifdef _WIN32
        _popen(fullCmd.c_str(), "r");
    #else
        popen(fullCmd.c_str(), "r");
    #endif
    if (!pipe) {
        result.success = false;
        result.exitCode = -1;
        Logger::error("Failed to start process.");
        writeMetadata(runInfo, result);
        return result;
    }
    
    std::array<char, 256> buffer{};
    while (fgets(buffer.data(), static_cast<int>(buffer.size()), pipe) != nullptr) {
        Logger::info(buffer.data());
    }

    const int status =
    #ifdef _WIN32
        _pclose(pipe);
    #else
        pclose(pipe);
    #endif
    auto endTime = std::chrono::steady_clock::now();

    std::chrono::duration<double> elapsed = endTime - startTime;
    result.executionTime = elapsed.count();

#ifdef _WIN32
    result.exitCode = status;
    result.success = (status == 0);
#else
    if (status >= 0 && WIFEXITED(status)) {
        result.exitCode = WEXITSTATUS(status);
        result.success = (result.exitCode == 0);
    } else {
        result.exitCode = -1;
        result.success = false;
    }
#endif

    writeMetadata(runInfo, result);

    Logger::info("--------------------------------------------------");
    if (result.success) {
        Logger::success("Finished " + runInfo.runId + " | Status: SUCCESS | Time: " + std::to_string(result.executionTime) + "s");
    } else {
        Logger::error("Finished " + runInfo.runId + " | Status: FAILED | Time: " + std::to_string(result.executionTime) + "s");
    }

    return result;
}

int Executor::runInDirectory(const std::string& command,
                             const std::filesystem::path& directory) const {
    WorkingDirectoryGuard workingDirectory(directory);
    Logger::info("Command: " + command);

    const std::string fullCommand = command + " 2>&1";
    FILE* pipe =
    #ifdef _WIN32
        _popen(fullCommand.c_str(), "r");
    #else
        popen(fullCommand.c_str(), "r");
    #endif
    if (!pipe) {
        Logger::error("Failed to start process.");
        return -1;
    }

    std::array<char, 256> buffer{};
    while (fgets(buffer.data(), static_cast<int>(buffer.size()), pipe) != nullptr) {
        Logger::info(buffer.data());
    }

    const int status =
    #ifdef _WIN32
        _pclose(pipe);
    #else
        pclose(pipe);
    #endif

#ifdef _WIN32
    return status;
#else
    if (status >= 0 && WIFEXITED(status)) {
        return WEXITSTATUS(status);
    }
    return -1;
#endif
}

void Executor::writeMetadata(const RunInfo& runInfo,
                             const RunResult& result) const {
    fs::path metaPath = runInfo.runDirectory / "meta.txt";
    Logger::debug("Writing metadata file: " + metaPath.string());
    std::ofstream metaFile(metaPath);
    if (!metaFile.is_open()) {
        Logger::error("Failed to open metadata file: " + metaPath.string());
        return;
    }

    std::time_t now = std::time(nullptr);
    metaFile << "run_id=" << runInfo.runId << "\n";
    metaFile << "timestamp=" << std::ctime(&now);
    metaFile << "command=" << result.commandExecuted << "\n";
    metaFile << "status=" << (result.success ? "SUCCESS" : "FAILED") << "\n";
    metaFile << "exit_code=" << result.exitCode << "\n";
    metaFile << "execution_time=" << result.executionTime << "\n";
    if (!metaFile.good()) {
        Logger::error("Failed while writing metadata file: " + metaPath.string());
    }
}