#include "hardware_config.h"
#include "logger.h"
#include <stdexcept>

namespace {

std::string quoteArgument(const std::string& value) {
#ifdef _WIN32
    std::string quoted = "\"";
    for (char c : value) {
        if (c == '"') {
            quoted += "\\\"";
        } else {
            quoted += c;
        }
    }
    quoted += '"';
    return quoted;
#else
    std::string quoted = "'";
    for (char c : value) {
        if (c == '\'') {
            quoted += "'\\''";
        } else {
            quoted += c;
        }
    }
    quoted += '\'';
    return quoted;
#endif
}

}

void HardwareConfig::setLmpBinaryPath(std::string binaryPath) {
    if (binaryPath.empty()) {
        throw std::invalid_argument("LAMMPS binary path cannot be empty");
    }
    _lmpBinaryPath = std::move(binaryPath);
}

void HardwareConfig::setBackend(ComputeBackend backend) {
    _backend = backend;
    Logger::debug(std::string("Backend set to: ") + (_backend == ComputeBackend::GPU ? "GPU" : "CPU"));
}

void HardwareConfig::setMPIRanks(int mpiRanks) {
    if (mpiRanks <= 0) {
        throw std::invalid_argument("MPI ranks must be greater than zero");
    }
    _mpiRanks = mpiRanks;
    Logger::debug("MPI ranks set to: " + std::to_string(_mpiRanks));
}

void HardwareConfig::setGPUCount(int gpuCount) {
    if (gpuCount <= 0) {
        throw std::invalid_argument("GPU count must be greater than zero");
    }
    _gpuCount = gpuCount;
    Logger::debug("GPU count set to: " + std::to_string(_gpuCount));
}

void HardwareConfig::setGPUNeigh(bool gpuNeigh) {
    _gpuNeigh = gpuNeigh;
    Logger::debug(std::string("GPU neigh set to: ") + (_gpuNeigh ? "yes" : "no"));
}

std::string HardwareConfig::buildExecutionCommand(const std::string& input) const {
    std::ostringstream cmd;

    if(_mpiRanks > 1)
        cmd << "mpirun -np " << _mpiRanks << " ";

    cmd << quoteArgument(_lmpBinaryPath) << " ";

    if(_backend == ComputeBackend::GPU)
        cmd << "-sf gpu -pk gpu " << _gpuCount << " neigh " << (_gpuNeigh ? "yes" : "no") << " ";
    
    cmd << "-in " << quoteArgument(input);

    std::string finalCmd = cmd.str();
    Logger::debug("Built execution command: " + finalCmd);
    return finalCmd;
}