#include "workspace_manager.h"
#include "logger.h"
#include <algorithm>
#include <charconv>
#include <iomanip>
#include <limits>
#include <sstream>
#include <stdexcept>

WorkspaceManager::WorkspaceManager(const fs::path& projectRoot)
    : _rootPath(fs::absolute(projectRoot).lexically_normal()),
      _snapDir(_rootPath / ".snapmd"),
      _runsDir(_snapDir / "runs") {
    Logger::debug("WorkspaceManager constructed with root: " + _rootPath.string());
}

void WorkspaceManager::initialize() {
    std::error_code ec;
    fs::create_directories(_runsDir, ec);
    if (ec) {
        throw std::runtime_error("Failed to create workspace directory '" +
                                 _runsDir.string() + "': " + ec.message());
    }
    const bool runsIsDirectory = fs::is_directory(_runsDir, ec);
    if (ec || !runsIsDirectory) {
        throw std::runtime_error("Workspace runs path is not a directory: " +
                                 _runsDir.string() +
                                 (ec ? ": " + ec.message() : std::string()));
    }
}

bool WorkspaceManager::isInitialized() const {
    std::error_code ec;
    const bool runsExist = fs::exists(_runsDir, ec);
    if (ec) {
        throw std::runtime_error("Failed to inspect workspace '" + _runsDir.string() +
                                 "': " + ec.message());
    }
    const bool configExists = fs::exists(_rootPath / "snapmd.yml", ec);
    if (ec) {
        throw std::runtime_error("Failed to inspect config '" +
                                 (_rootPath / "snapmd.yml").string() +
                                 "': " + ec.message());
    }
    return runsExist || configExists;
}

std::string WorkspaceManager::formatRunId(int id) const {
    std::ostringstream oss;
    oss << "run_" << std::setw(3) << std::setfill('0') << id;
    Logger::debug("Formatted run id: " + oss.str());
    return oss.str();
}

int WorkspaceManager::getNextRunNumber() const {
    int maxId = 0;
    std::error_code ec;
    if (!fs::exists(_runsDir, ec)) {
        if (ec) {
            throw std::runtime_error("Failed to inspect runs directory '" +
                                     _runsDir.string() + "': " + ec.message());
        }
        return 1;
    }

    for (const auto& entry : fs::directory_iterator(_runsDir, ec)) {
        if (ec) {
            throw std::runtime_error("Failed to read runs directory '" +
                                     _runsDir.string() + "': " + ec.message());
        }
        if (entry.is_directory()) {
            std::string dirName = entry.path().filename().string();
            if (dirName.rfind("run_", 0) == 0 && dirName.size() > 4) {
                int currentId = 0;
                const std::string number = dirName.substr(4);
                const auto parsed = std::from_chars(number.data(),
                                                    number.data() + number.size(),
                                                    currentId);
                if (parsed.ec == std::errc{} &&
                    parsed.ptr == number.data() + number.size() && currentId > 0) {
                    maxId = std::max(maxId, currentId);
                } else {
                    Logger::warn("Ignoring non-numeric run directory: " + dirName);
                }
            }
            if (ec) {
                throw std::runtime_error("Failed to read runs directory '" +
                                         _runsDir.string() + "': " + ec.message());
            }
            if (maxId == std::numeric_limits<int>::max()) {
                throw std::runtime_error("Run ID space is exhausted");
            }
        }
    }
    Logger::debug("Next run number calculated: " + std::to_string(maxId + 1));
    return maxId + 1;
}

RunInfo WorkspaceManager::createRunSnapshot(const fs::path& inputScriptPath,
                                            const std::vector<fs::path>&) {
    if (!isInitialized()) {
        initialize();
    }

    const fs::path resolvedInput = inputScriptPath.is_relative()
                                       ? (_rootPath / inputScriptPath)
                                       : inputScriptPath;
    Logger::debug("Resolved input script path: " + resolvedInput.string());

    std::error_code ec;
    if (!fs::is_regular_file(resolvedInput, ec) || ec) {
        throw std::runtime_error("Input script not found: " + resolvedInput.string());
    }

    int nextId = getNextRunNumber();
    std::string runId = formatRunId(nextId);
    fs::path newRunDir = _runsDir / runId;

    Logger::debug("Creating snapshot directory: " + newRunDir.string());
    fs::create_directories(newRunDir, ec);
    if (ec) {
        throw std::runtime_error("Failed to create run snapshot directory '" +
                                 newRunDir.string() + "': " + ec.message());
    }

    fs::path destInput = newRunDir / resolvedInput.filename();
    Logger::debug("Copying input script to: " + destInput.string());
    fs::copy_file(resolvedInput, destInput, fs::copy_options::overwrite_existing, ec);
    if (ec) {
        throw std::runtime_error("Failed to snapshot input file '" + resolvedInput.string() +
                                 "': " + ec.message());
    }

    Logger::info("Snapshot created successfully for " + runId);
    return RunInfo{runId, newRunDir, destInput};
}

bool WorkspaceManager::restoreRun(const std::string& runId, const fs::path& targetFileName) {
    if (runId.empty() || fs::path(runId).filename() != fs::path(runId)) {
        Logger::error("Invalid run ID: " + runId);
        return false;
    }
    fs::path targetRunDir = _runsDir / runId;
    Logger::debug("Attempting to restore run: " + runId + " from " + targetRunDir.string());
    std::error_code ec;
    if (!fs::is_directory(targetRunDir, ec) || ec) {
        Logger::error("Target run directory not found: " + targetRunDir.string());
        return false;
    }

    for (const auto& entry : fs::directory_iterator(targetRunDir, ec)) {
        if (ec) {
            Logger::error("Failed to read run directory '" + targetRunDir.string() +
                          "': " + ec.message());
            return false;
        }
        std::string fname = entry.path().filename().string();
        if (fname.rfind("in.", 0) == 0) {
            fs::path destination = targetFileName.empty() ? (_rootPath / fname) : (_rootPath / targetFileName);
            Logger::debug("Restoring " + entry.path().string() + " to " + destination.string());
            fs::copy_file(entry.path(), destination, fs::copy_options::overwrite_existing, ec);
            if (ec) {
                Logger::error("Failed to restore input file to '" + destination.string() +
                              "': " + ec.message());
                return false;
            }
            return true;
        }
    }
    if (ec) {
        Logger::error("Failed to read run directory '" + targetRunDir.string() +
                      "': " + ec.message());
        return false;
    }
    Logger::error("No 'in.*' file found to restore in " + targetRunDir.string());
    return false;
}

std::vector<std::string> WorkspaceManager::listRuns() const {
    std::vector<std::string> runs;
    std::error_code ec;
    if (!fs::exists(_runsDir, ec)) {
        Logger::error("Cannot list runs; directory does not exist: " + _runsDir.string());
        return runs;
    }

    if (ec) {
        Logger::error("Cannot inspect runs directory '" + _runsDir.string() +
                      "': " + ec.message());
        return runs;
    }
    for (const auto& entry : fs::directory_iterator(_runsDir, ec)) {
        if (ec) {
            Logger::error("Cannot read runs directory '" + _runsDir.string() +
                          "': " + ec.message());
            return {};
        }
        if (entry.is_directory()) {
            runs.push_back(entry.path().filename().string());
        }
    }
    if (ec) {
        Logger::error("Cannot read runs directory '" + _runsDir.string() +
                      "': " + ec.message());
        return {};
    }
    std::sort(runs.begin(), runs.end());
    Logger::info("Found " + std::to_string(runs.size()) + " run(s).");
    return runs;
}