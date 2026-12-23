#pragma once

#include <sstream>
#include <string>
#include <utility>

enum class ComputeBackend {
    CPU, 
    GPU
};

class HardwareConfig {
private:
    std::string _lmpBinaryPath;
    ComputeBackend _backend;
    int _mpiRanks;
    int _gpuCount;
    bool _gpuNeigh;

public:
    HardwareConfig(std::string binaryPath = "lmp",
                   ComputeBackend backend = ComputeBackend::CPU,
                   int mpiRanks = 4,
                   int gpuCount = 1,
                   bool gpuNeigh = true)
        : _lmpBinaryPath(std::move(binaryPath)),
          _backend(backend),
          _mpiRanks(mpiRanks),
          _gpuCount(gpuCount),
          _gpuNeigh(gpuNeigh) {}

    const std::string& lmpBinaryPath() const noexcept { return _lmpBinaryPath; }
    ComputeBackend backend() const noexcept { return _backend; }
    int mpiRanks() const noexcept { return _mpiRanks; }
    int gpuCount() const noexcept { return _gpuCount; }
    bool gpuNeigh() const noexcept { return _gpuNeigh; }

    void setLmpBinaryPath(std::string binaryPath);
    void setBackend(ComputeBackend backend);
    void setMPIRanks(int mpiRanks);
    void setGPUCount(int gpuCount);
    void setGPUNeigh(bool gpuNeigh);

    std::string buildExecutionCommand(const std::string& input) const;
};