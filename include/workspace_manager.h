#pragma once

#include <filesystem>
#include <string>
#include <vector>

namespace fs = std::filesystem;

struct RunInfo {
    std::string runId;     
    fs::path runDirectory; 
    fs::path inputScript;
};

class WorkspaceManager {
private:
    fs::path _rootPath;
    fs::path _snapDir;
    fs::path _runsDir;

    std::string formatRunId(int id) const;
    int getNextRunNumber() const;

public:
    explicit WorkspaceManager(const fs::path& projectRoot = fs::current_path());

    void initialize();
    bool isInitialized() const;

    
    RunInfo createRunSnapshot(const fs::path& inputScriptPath,
                              const std::vector<fs::path>& extraFiles = {});

    bool restoreRun(const std::string& runId, const fs::path& targetFileName = "");

    std::vector<std::string> listRuns() const;
};