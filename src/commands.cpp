#include "commands.h"

std::string Commands::toLower(const std::string& s) {
    std::string result;
    for (char c : s) {
        result += static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    }
    return result;
}

fs::path Commands::resolveRoot(const ParsedCommand& cmd) {
    auto it = cmd.flags.find("dir");
    if (it != cmd.flags.end()) {
        return fs::path(it->second);
    }
    return fs::current_path();
}

HardwareConfig Commands::buildHardwareConfig(const ParsedCommand& cmd) {
    bool useGpu = false;
    int gpuCount = 1;
    auto itGpu = cmd.flags.find("gpu");
    if (itGpu != cmd.flags.end()) {
        useGpu = true;
        gpuCount = std::stoi(itGpu->second);
    }
    int np = 1;
    auto itNp = cmd.flags.find("np");
    if (itNp != cmd.flags.end()) {
        np = std::stoi(itNp->second);
    }
    bool neigh = true;
    auto itNeigh = cmd.flags.find("neigh");
    if (itNeigh != cmd.flags.end()) {
        neigh = (toLower(itNeigh->second) == "yes");
    }
    std::string lmp = "~/lammps_src/build/lmp";
    auto itLmp = cmd.flags.find("lmp");
    if (itLmp != cmd.flags.end()) {
        lmp = itLmp->second;
    }
    ComputeBackend backend = useGpu ? ComputeBackend::GPU : ComputeBackend::CPU;
    return HardwareConfig(lmp, backend, np, gpuCount, neigh);
}

int Commands::executeInput(const ParsedCommand& cmd, const fs::path& inputPath) {
    fs::path root = resolveRoot(cmd);
    HardwareConfig hc = buildHardwareConfig(cmd);
    WorkspaceManager wm(root);
    RunInfo runInfo = wm.createRunSnapshot(inputPath, {});
    Executor ex;
    RunResult result = ex.executeRun(hc, runInfo);
    if (result.success) {
        Logger::success("Run " + runInfo.runId + " completed successfully");
        return 0;
    } else {
        Logger::error("Run " + runInfo.runId + " failed");
        return 1;
    }
}

int Commands::init(const ParsedCommand &cmd)
{
    fs::path root = Commands::resolveRoot(cmd);
    WorkspaceManager wm(root);
    wm.initialize();
    Logger::info("Workspace initialized at: " + root.string());
    return 0;
}

int Commands::run(const ParsedCommand& cmd) {
    auto it = cmd.flags.find("in");
    if (it == cmd.flags.end()) {
        throw std::runtime_error("Missing required option: -in/--input");
    }
    fs::path inputPath = fs::path(it->second);
    fs::path root = resolveRoot(cmd);
    if (!inputPath.is_absolute()) {
        inputPath = root / inputPath;
    }
    if (!fs::exists(inputPath)) {
        throw std::runtime_error("Input file not found: " + it->second);
    }
    return executeInput(cmd, inputPath);
}

int Commands::rerun(const ParsedCommand& cmd) {
    fs::path root = resolveRoot(cmd);
    WorkspaceManager wm(root);
    std::string runId;
    if (!cmd.args.empty()) {
        runId = cmd.args[0];
    } else {
        std::vector<std::string> runs = wm.listRuns();
        if (runs.empty()) {
            throw std::runtime_error("No runs found to rerun");
        }
        runId = runs.back();
    }
    fs::path runDir = root / ".snapmd" / "runs" / runId;
    if (!fs::is_directory(runDir)) {
        throw std::runtime_error("Run not found: " + runId);
    }
    fs::path inputPath;
    for (const auto& entry : fs::directory_iterator(runDir)) {
        std::string name = entry.path().filename().string();
        if (name.rfind("in.", 0) == 0) {
            inputPath = entry.path();
            break;
        }
    }
    if (inputPath.empty()) {
        throw std::runtime_error("No input script found for run: " + runId);
    }
    return executeInput(cmd, inputPath);
}

int Commands::list(const ParsedCommand& cmd) {
    fs::path root = resolveRoot(cmd);
    WorkspaceManager wm(root);
    std::vector<std::string> runs = wm.listRuns();
    if (runs.empty()) {
        Logger::info("No runs found.");
        return 0;
    }
    for (const auto& r : runs) {
        Logger::info("Run: " + r);
    }
    return 0;
}

int Commands::restore(const ParsedCommand& cmd) {
    if (cmd.args.empty()) {
        throw std::runtime_error("Missing run ID for restore");
    }
    std::string runId = cmd.args[0];
    std::string to;
    auto it = cmd.flags.find("to");
    if (it != cmd.flags.end()) {
        to = it->second;
    }
    fs::path root = resolveRoot(cmd);
    WorkspaceManager wm(root);
    bool ok = wm.restoreRun(runId, to);
    if (ok) {
        Logger::success("Restored run " + runId);
    } else {
        Logger::warn("Run not found or no input file to restore: " + runId);
    }
    return ok ? 0 : 1;
}