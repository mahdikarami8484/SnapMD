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

RunResult Executor::executeRun(const HardwareConfig &hwConfig, const RunInfo &runInfo) const
{
    RunResult result{};
    std::string inputFileName = runInfo.inputScript.filename().string();
    std::string baseCmd = hwConfig.buildExecutionCommand(inputFileName);
    std::string fullCmd = baseCmd + " 2>&1";
    result.commandExecuted = baseCmd;

    fs::path originalPath = fs::current_path();
    fs::current_path(runInfo.runDirectory);

    // fs::path logFilePath = runInfo.runDirectory / "log.snapmd";
    // std::ofstream logFile(logFilePath);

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
        fs::current_path(originalPath);
        result.success = false;
        result.exitCode = -1;
        Logger::error("Failed to start process.");
        return result;
    }
    
    std::array<char, 256> buffer{};
    while (fgets(buffer.data(), static_cast<int>(buffer.size()), pipe) != nullptr) {
        Logger::info(buffer.data());
        /* No need to write to log file because lammps make it itself */
        // if (logFile.is_open()) {
        //     logFile << buffer.data();
        // }
    }

        int status =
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
    if (WIFEXITED(status)) {
        result.exitCode = WEXITSTATUS(status);
        result.success = (result.exitCode == 0);
    } else {
        result.exitCode = -1;
        result.success = false;
    }
#endif

    // logFile.close();
    fs::current_path(originalPath);

    writeMetadata(runInfo, result);

    Logger::info("--------------------------------------------------");
    if (result.success) {
        Logger::success("Finished " + runInfo.runId + " | Status: SUCCESS | Time: " + std::to_string(result.executionTime) + "s");
    } else {
        Logger::error("Finished " + runInfo.runId + " | Status: FAILED | Time: " + std::to_string(result.executionTime) + "s");
    }

    return result;
}


void Executor::writeMetadata(const RunInfo& runInfo,
                             const RunResult& result) const {
    fs::path metaPath = runInfo.runDirectory / "meta.txt";
    Logger::debug("Writing metadata file: " + metaPath.string());
    std::ofstream metaFile(metaPath);
    if (!metaFile.is_open()) {
        return;
    }

    std::time_t now = std::time(nullptr);
    metaFile << "run_id=" << runInfo.runId << "\n";
    metaFile << "timestamp=" << std::ctime(&now);
    metaFile << "command=" << result.commandExecuted << "\n";
    metaFile << "status=" << (result.success ? "SUCCESS" : "FAILED") << "\n";
    metaFile << "exit_code=" << result.exitCode << "\n";
    metaFile << "execution_time=" << result.executionTime << "\n";
}