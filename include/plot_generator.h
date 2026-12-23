// include/plot_generator.h
#pragma once
#include "output_scanner.h"
#include <filesystem>
#include <vector>

class PlotGenerator {
public:
    static std::vector<fs::path> generateScripts(const fs::path& runDir,
                                                 const std::vector<LammpsOutputSpec>& specs);
};