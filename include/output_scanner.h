#pragma once

#include <filesystem>
#include <string>
#include <vector>

namespace fs = std::filesystem;

enum class OutputKind {
    AveTime,
    AveChunk,
    Dump,
    Print
};

struct LammpsOutputSpec {
    std::string id;         
    OutputKind kind;
    std::string filePath;   
    std::string units;       
    std::vector<std::string> columns; 
};

class OutputScanner {
public:
    static std::string detectUnits(const fs::path& inputScript);
    static std::vector<LammpsOutputSpec> scan(const fs::path& inputScript);
};