#include "commands.h"

#include <charconv>
#include <cctype>
#include <algorithm>
#include <fstream>
#include <stdexcept>

namespace {

int parsePositiveOption(const std::string& value, const std::string& option) {
    int parsedValue = 0;
    const auto parsed = std::from_chars(value.data(), value.data() + value.size(), parsedValue);
    if (parsed.ec != std::errc{} || parsed.ptr != value.data() + value.size() ||
        parsedValue <= 0) {
        throw std::runtime_error("Invalid positive integer for " + option + ": " + value);
    }
    return parsedValue;
}

bool parseRunNumber(const std::string& runId, int& number) {
    if (runId.rfind("run_", 0) != 0) {
        return false;
    }
    const std::string suffix = runId.substr(4);
    const auto parsed = std::from_chars(suffix.data(), suffix.data() + suffix.size(), number);
    return !suffix.empty() && parsed.ec == std::errc{} &&
           parsed.ptr == suffix.data() + suffix.size() && number > 0;
}

}

std::string Commands::toLower(const std::string& s) {
    std::string result;
    for (char c : s) {
        result += static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    }
    return result;
}

fs::path Commands::resolveRoot(const ParsedCommand& cmd) {
    const auto it = cmd.flags.find("dir");
    const fs::path root = it != cmd.flags.end() ? fs::path(it->second)
                                                : fs::current_path();
    return fs::absolute(root).lexically_normal();
}

HardwareConfig Commands::buildHardwareConfig(const ParsedCommand& cmd,
                                             const SnapMDConfig& config) {
    HardwareConfig hardware = config.hardware;
    if (const auto it = cmd.flags.find("lmp"); it != cmd.flags.end()) {
        hardware.setLmpBinaryPath(it->second);
    }
    if (const auto it = cmd.flags.find("np"); it != cmd.flags.end()) {
        hardware.setMPIRanks(parsePositiveOption(it->second, "--np"));
    }
    if (const auto it = cmd.flags.find("gpu"); it != cmd.flags.end()) {
        hardware.setGPUCount(parsePositiveOption(it->second, "--gpu"));
        hardware.setBackend(ComputeBackend::GPU);
    }
    if (cmd.flags.find("cpu") != cmd.flags.end()) {
        hardware.setBackend(ComputeBackend::CPU);
    }
    if (const auto it = cmd.flags.find("neigh"); it != cmd.flags.end()) {
        hardware.setGPUNeigh(toLower(it->second) == "yes" ||
                             toLower(it->second) == "true");
    }
    if (const auto it = cmd.flags.find("backend"); it != cmd.flags.end()) {
        hardware.setBackend(toLower(it->second) == "gpu"
                                 ? ComputeBackend::GPU
                                 : ComputeBackend::CPU);
    }
    return hardware;
}

int Commands::executeInput(const ParsedCommand& cmd, const SnapMDConfig& config,
                           const fs::path& inputPath) {
    WorkspaceManager workspace(resolveRoot(cmd));
    const RunInfo runInfo = workspace.createRunSnapshot(inputPath);
    Executor executor;
    const RunResult result = executor.executeRun(buildHardwareConfig(cmd, config), runInfo);
    if (result.success) {
        Logger::success("Run " + runInfo.runId + " completed successfully");
        return 0;
    }
    Logger::error("Run " + runInfo.runId + " failed");
    return 1;
}

int Commands::init(const ParsedCommand& cmd, const SnapMDConfig&) {
    const fs::path root = resolveRoot(cmd);
    WorkspaceManager workspace(root);
    if (workspace.isInitialized()) {
        Logger::error("Workspace is already initialized at: " + root.string());
        return 1;
    }
    
    workspace.initialize();
    if (!ConfigLoader::createDefault(root / ".snapmd" / "snapmd.yml")) {
        return 1;
    }
    Logger::success("Workspace initialized at: " + root.string());
    return 0;
}

int Commands::create(const ParsedCommand& cmd, const SnapMDConfig&) {
    if (cmd.args.size() != 1) {
        throw std::runtime_error("Usage: snapmd create <name|path> [--dir <parent>] [--force]");
    }

    fs::path target(cmd.args.front());
    if (!target.is_absolute()) {
        const auto parent = cmd.flags.find("dir");
        target = (parent != cmd.flags.end() ? fs::path(parent->second) : fs::current_path()) /
                 target;
    }
    target = fs::absolute(target).lexically_normal();

    std::error_code ec;
    const bool targetExists = fs::exists(target, ec);
    if (ec) {
        throw std::runtime_error("Failed to inspect project path '" + target.string() +
                                 "': " + ec.message());
    }
    const bool force = cmd.flags.find("force") != cmd.flags.end();
    if (targetExists && !force) {
        Logger::error("Project path already exists (use --force to scaffold into it): " +
                      target.string());
        return 1;
    }

    fs::create_directories(target, ec);
    if (ec) {
        throw std::runtime_error("Failed to create project directory '" + target.string() +
                                 "': " + ec.message());
    }
    if (!fs::is_directory(target, ec) || ec) {
        throw std::runtime_error("Project path is not a directory: " + target.string());
    }

    const fs::path samplePath = target / "in.lj_sample";
    std::ofstream sample(samplePath, std::ios::out | std::ios::trunc);
    if (!sample) {
        throw std::runtime_error("Failed to create sample input: " + samplePath.string());
    }
    sample << "units lj\n"
           << "atom_style atomic\n"
           << "lattice fcc 0.8442\n"
           << "region box block 0 4 0 4 0 4\n"
           << "create_box 1 box\n"
           << "create_atoms 1 box\n"
           << "mass 1 1.0\n"
           << "pair_style lj/cut 2.5\n"
           << "pair_coeff 1 1 1.0 1.0 2.5\n"
           << "velocity all create 1.0 87287 loop geom\n"
           << "neighbor 0.3 bin\n"
           << "timestep 0.005\n"
           << "thermo 100\n"
           << "run 1000\n";
    if (!sample.good()) {
        throw std::runtime_error("Failed while writing sample input: " +
                                 samplePath.string());
    }

    Logger::success("Created project scaffold at: " + target.string());
    Logger::info("Scaffolding does not initialize a SnapMD workspace; run 'snapmd init' there.");
    return 0;
}

int Commands::plot(const ParsedCommand& cmd, const SnapMDConfig&) {
    const fs::path root = resolveRoot(cmd);
    WorkspaceManager workspace(root);

    if (!workspace.isInitialized()) {
        throw std::runtime_error("Workspace is not initialized. Run 'snapmd init' first.");
    }

    std::string runId;
    const auto runFlag = cmd.flags.find("run");
    if (cmd.args.size() > 1 || (runFlag != cmd.flags.end() && !cmd.args.empty())) {
        throw std::runtime_error(
            "Usage: snapmd plot [run_id] [--run <run_id>] [--scripts <dir>] [--dir <path>]");
    }
    if (!cmd.args.empty()) {
        runId = cmd.args.front();
    } else if (runFlag != cmd.flags.end()) {
        runId = runFlag->second;
    }

    std::error_code ec;
    const std::vector<std::string> runs = workspace.listRuns();
    if (runs.empty()) {
        throw std::runtime_error("No runs found to plot");
    }

    if (runId.empty()) {
        int latestNumber = 0;
        for (const std::string& candidate : runs) {
            int candidateNumber = 0;
            if (parseRunNumber(candidate, candidateNumber) &&
                candidateNumber > latestNumber) {
                latestNumber = candidateNumber;
                runId = candidate;
            }
        }
        if (runId.empty()) {
            throw std::runtime_error("No valid runs found to plot");
        }
    } else {
        int runNumber = 0;
        if (fs::path(runId).filename() != fs::path(runId) ||
            !parseRunNumber(runId, runNumber)) {
            throw std::runtime_error("Invalid run ID: " + runId);
        }
        const fs::path runDir = root / ".snapmd" / "runs" / runId;
        if (!fs::is_directory(runDir, ec) || ec) {
            throw std::runtime_error("Run not found: " + runId);
        }
    }

    const fs::path runDir = root / ".snapmd" / "runs" / runId;
    std::vector<fs::path> scripts;
    fs::path workingDir = runDir;

    const auto scriptsFlag = cmd.flags.find("scripts");
    if (scriptsFlag != cmd.flags.end()) {
        fs::path customScriptsDir(scriptsFlag->second);
        if (customScriptsDir.is_relative()) {
            // اول نسبت به root چک کن، اگر نبود نسبت به cwd فعلی
            const fs::path fromRoot = root / customScriptsDir;
            customScriptsDir = fs::exists(fromRoot, ec) ? fromRoot : fs::absolute(customScriptsDir, ec);
        }
        if (!fs::is_directory(customScriptsDir, ec) || ec) {
            throw std::runtime_error("Scripts directory not found: " + customScriptsDir.string());
        }

        for (const auto& entry : fs::directory_iterator(customScriptsDir, ec)) {
            if (ec) {
                throw std::runtime_error("Failed reading scripts directory '" +
                                         customScriptsDir.string() + "': " + ec.message());
            }
            if (entry.is_regular_file() && entry.path().extension() == ".py") {
                scripts.push_back(entry.path());
            }
        }
        if (scripts.empty()) {
            Logger::warn("No Python scripts (*.py) found in: " + customScriptsDir.string());
            return 0;
        }
        std::sort(scripts.begin(), scripts.end());
    } else {
        fs::path inputScript;
        for (const auto& entry : fs::directory_iterator(runDir, ec)) {
            if (ec) {
                throw std::runtime_error("Failed reading run directory '" + runDir.string() +
                                         "': " + ec.message());
            }
            const std::string filename = entry.path().filename().string();
            if (entry.is_regular_file() && filename.rfind("in.", 0) == 0) {
                inputScript = entry.path();
                break;
            }
        }
        if (ec) {
            throw std::runtime_error("Failed reading run directory '" + runDir.string() +
                                     "': " + ec.message());
        }
        if (inputScript.empty()) {
            throw std::runtime_error("No input script found for run: " + runId);
        }

        const std::vector<LammpsOutputSpec> outputs = OutputScanner::scan(inputScript);
        if (outputs.empty()) {
            Logger::warn("No supported output files found in run " + runId);
            return 0;
        }

        scripts = PlotGenerator::generateScripts(runDir, outputs);
    }

    const std::string pythonBin =
#ifdef _WIN32
        "python";
#else
        "python3";
#endif

    Executor executor;
    for (const auto& script : scripts) {
        Logger::info("Running plot script: " + script.filename().string());
        const fs::path absScript = fs::weakly_canonical(script, ec);
        const std::string scriptArg = ec ? script.string() : absScript.string();
        const std::string command =
            pythonBin + " \"" + scriptArg + "\" \"" + runDir.string() + "\"";
        const int rc = executor.runInDirectory(command, workingDir);
        if (rc != 0) {
            Logger::error("Plot failed (" + script.filename().string() +
                          ") with exit code: " + std::to_string(rc));
            return 1;
        }
    }

    Logger::success("All plot scripts completed for " + runId);
    return 0;
}

int Commands::run(const ParsedCommand& cmd, const SnapMDConfig& config) {
    const auto it = cmd.flags.find("in");
    if (it == cmd.flags.end()) {
        throw std::runtime_error("Missing required option: -in/--input");
    }
    fs::path inputPath(it->second);
    const fs::path root = resolveRoot(cmd);
    if (!inputPath.is_absolute()) {
        inputPath = root / inputPath;
    }
    std::error_code ec;
    if (!fs::is_regular_file(inputPath, ec) || ec) {
        throw std::runtime_error("Input file not found or is not a regular file: " +
                                 inputPath.string());
    }
    return executeInput(cmd, config, inputPath);
}

int Commands::rerun(const ParsedCommand& cmd, const SnapMDConfig& config) {
    const fs::path root = resolveRoot(cmd);
    WorkspaceManager workspace(root);
    std::string runId;
    if (!cmd.args.empty()) {
        runId = cmd.args.front();
    } else {
        const std::vector<std::string> runs = workspace.listRuns();
        if (runs.empty()) {
            throw std::runtime_error("No runs found to rerun");
        }
        runId = runs.back();
    }
    if (runId.empty() || fs::path(runId).filename() != fs::path(runId)) {
        throw std::runtime_error("Invalid run ID: " + runId);
    }

    const fs::path runDirectory = root / ".snapmd" / "runs" / runId;
    std::error_code ec;
    if (!fs::is_directory(runDirectory, ec) || ec) {
        throw std::runtime_error("Run not found: " + runId);
    }
    fs::path inputPath;
    for (const auto& entry : fs::directory_iterator(runDirectory)) {
        if (entry.is_regular_file() &&
            entry.path().filename().string().rfind("in.", 0) == 0) {
            inputPath = entry.path();
            break;
        }
    }
    if (inputPath.empty()) {
        throw std::runtime_error("No input script found for run: " + runId);
    }
    return executeInput(cmd, config, inputPath);
}

int Commands::list(const ParsedCommand& cmd, const SnapMDConfig&) {
    WorkspaceManager workspace(resolveRoot(cmd));
    const std::vector<std::string> runs = workspace.listRuns();
    if (runs.empty()) {
        Logger::info("No runs found.");
        return 0;
    }
    for (const auto& run : runs) {
        Logger::info("Run: " + run);
    }
    return 0;
}

int Commands::restore(const ParsedCommand& cmd, const SnapMDConfig&) {
    if (cmd.args.size() != 1) {
        throw std::runtime_error("Restore requires exactly one run ID");
    }
    const auto target = cmd.flags.find("to");
    WorkspaceManager workspace(resolveRoot(cmd));
    const bool restored = workspace.restoreRun(
        cmd.args.front(), target != cmd.flags.end() ? fs::path(target->second) : fs::path{});
    if (restored) {
        Logger::success("Restored run " + cmd.args.front());
    } else {
        Logger::warn("Run not found or no input file to restore: " + cmd.args.front());
    }
    return restored ? 0 : 1;
}
