#include "workspace_manager.h"
#include "logger.h"
#include <algorithm>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <stdexcept>

WorkspaceManager::WorkspaceManager(const fs::path& projectRoot)
    : _rootPath(fs::weakly_canonical(projectRoot)),
      _snapDir(_rootPath / ".snapmd"),
      _runsDir(_snapDir / "runs") {
    Logger::debug("WorkspaceManager constructed with root: " + _rootPath.string());
}

void WorkspaceManager::initialize() {
    if (!fs::exists(_runsDir)) {
        Logger::debug("Creating runs directory: " + _runsDir.string());
        fs::create_directories(_runsDir);
    } else {
        Logger::debug("Runs directory already exists: " + _runsDir.string());
    }
}

bool WorkspaceManager::isInitialized() const {
    return fs::exists(_snapDir) && fs::exists(_runsDir);
}

std::string WorkspaceManager::formatRunId(int id) const {
    std::ostringstream oss;
    oss << "run_" << std::setw(3) << std::setfill('0') << id;
    return oss.str();
}

int WorkspaceManager::getNextRunNumber() const {
    int maxId = 0;
    if (!fs::exists(_runsDir)) {
        Logger::debug("Runs directory does not exist, starting at run number 1.");
        return 1;
    }

    for (const auto& entry : fs::directory_iterator(_runsDir)) {
        if (entry.is_directory()) {
            std::string dirName = entry.path().filename().string();
            if (dirName.rfind("run_", 0) == 0 && dirName.size() > 4) {
                try {
                    int currentId = std::stoi(dirName.substr(4));
                    if (currentId > maxId) {
                        maxId = currentId;
                    }
                } catch (...) {
                    Logger::debug("Ignoring non-numeric run directory: " + dirName);
                }
            }
        }
    }
    Logger::debug("Next run number calculated: " + std::to_string(maxId + 1));
    return maxId + 1;
}

RunInfo WorkspaceManager::createRunSnapshot(const fs::path& inputScriptPath,
                                            const std::vector<fs::path>& extraFiles) {
    if (!isInitialized())
        initialize();

        
    fs::path resolvedInput = inputScriptPath.is_relative() 
                            ? (_rootPath / inputScriptPath) 
                            : inputScriptPath;
    Logger::debug("Resolved input script path: " + resolvedInput.string());

    if (!fs::exists(resolvedInput)) {
        Logger::debug("Input script not found at: " + resolvedInput.string());
        throw std::runtime_error("Input script not found: " + resolvedInput.string());
    }

    int nextId = getNextRunNumber();
    std::string runId = formatRunId(nextId);
    fs::path newRunDir = _runsDir / runId;

    Logger::debug("Creating snapshot directory: " + newRunDir.string());
    fs::create_directories(newRunDir);

    fs::path destInput = newRunDir / resolvedInput.filename();
    Logger::debug("Copying input script to: " + destInput.string());
    fs::copy_file(resolvedInput, destInput, fs::copy_options::overwrite_existing);

    // for (const auto& extra : extraFiles) {
    //     if (fs::exists(extra)) {
    //         fs::path destExtra = newRunDir / extra.filename();
    //         fs::copy_file(extra, destExtra, fs::copy_options::overwrite_existing);
    //     }
    // }

    /* برای دیتا فایل که هنوز نیاز نیست. */

    Logger::debug("Snapshot created successfully for " + runId);
    return RunInfo{runId, newRunDir, destInput};
}

bool WorkspaceManager::restoreRun(const std::string& runId, const fs::path& targetFileName) {
    fs::path targetRunDir = _runsDir / runId;
    Logger::debug("Attempting to restore run: " + runId + " from " + targetRunDir.string());
    if (!fs::exists(targetRunDir) || !fs::is_directory(targetRunDir)) {
        Logger::debug("Target run directory not found: " + targetRunDir.string());
        return false;
    }

    for (const auto& entry : fs::directory_iterator(targetRunDir)) {
        std::string fname = entry.path().filename().string();
        if (fname.rfind("in.", 0) == 0) {
            fs::path destination = targetFileName.empty() ? (_rootPath / fname) : (_rootPath / targetFileName);
            Logger::debug("Restoring " + entry.path().string() + " to " + destination.string());
            fs::copy_file(entry.path(), destination, fs::copy_options::overwrite_existing);
            return true;
        }
    }
    Logger::debug("No 'in.*' file found to restore in " + targetRunDir.string());
    return false;
}

std::vector<std::string> WorkspaceManager::listRuns() const {
    std::vector<std::string> runs;
    if (!fs::exists(_runsDir)) {
        Logger::debug("Cannot list runs; directory does not exist: " + _runsDir.string());
        return runs;
    }

    for (const auto& entry : fs::directory_iterator(_runsDir)) {
        if (entry.is_directory()) {
            runs.push_back(entry.path().filename().string());
        }
    }
    std::sort(runs.begin(), runs.end());
    Logger::debug("Found " + std::to_string(runs.size()) + " run(s).");
    return runs;
}