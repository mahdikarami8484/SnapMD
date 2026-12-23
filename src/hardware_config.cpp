#include "hardware_config.h"
#include "logger.h"

void HardwareConfig::setBackend(ComputeBackend backend) {
    _backend = backend;
    Logger::debug(std::string("Backend set to: ") + (_backend == ComputeBackend::GPU ? "GPU" : "CPU"));
}

void HardwareConfig::setMPIRanks(int mpiRanks) {
    _mpiRanks = mpiRanks;
    Logger::debug("MPI ranks set to: " + std::to_string(_mpiRanks));
}

void HardwareConfig::setGPUCount(int gpuCount) {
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

    cmd << _lmpBinaryPath << " ";

    if(_backend == ComputeBackend::GPU)
        cmd << "-sf gpu -pk gpu " << _gpuCount << " neigh " << (_gpuNeigh ? "yes" : "no") << " ";
    
    cmd << "-in " << input;

    std::string finalCmd = cmd.str();
    Logger::debug("Built execution command: " + finalCmd);
    return finalCmd;
}