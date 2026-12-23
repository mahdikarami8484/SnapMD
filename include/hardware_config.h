#pragma once

#include <iostream>
#include <sstream>
#include <string>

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
                :   _lmpBinaryPath(std::move(binaryPath)),
                    _backend(backend),
                    _mpiRanks(mpiRanks),
                    _gpuCount(gpuCount),
                    _gpuNeigh(gpuNeigh) {}

        void setBackend(ComputeBackend backend);
        void setMPIRanks(int mpiRanks);
        void setGPUCount(int gpuCount);
        void setGPUNeigh(bool gpuNeigh);

        std::string buildExecutionCommand(const std::string& input) const;
};