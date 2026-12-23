#include "output_scanner.h"
#include "logger.h"
#include <fstream>
#include <sstream>
#include <algorithm>
#include <cctype>
#include <stdexcept>

namespace {

std::string trim(const std::string& s) {
    auto b = s.find_first_not_of(" \t\r\n");
    if (b == std::string::npos) return "";
    auto e = s.find_last_not_of(" \t\r\n");
    return s.substr(b, e - b + 1);
}

std::string stripComment(const std::string& line) {
    auto pos = line.find('#');
    return pos == std::string::npos ? line : line.substr(0, pos);
}

std::vector<std::string> tokenize(const std::string& line) {
    std::istringstream iss(line);
    std::vector<std::string> tokens;
    std::string tok;
    while (iss >> tok) tokens.push_back(tok);
    return tokens;
}

std::vector<std::string> readLogicalLines(const fs::path& path) {
    std::ifstream in(path);
    if (!in.is_open()) {
        throw std::runtime_error("Failed to open LAMMPS input script: " + path.string());
    }
    std::vector<std::string> statements;
    std::string current;
    std::string line;

    while (std::getline(in, line)) {
        line = trim(stripComment(line));
        if (line.empty()) continue;

        bool continued = false;
        if (!line.empty() && line.back() == '&') {
            continued = true;
            line.pop_back();
            line = trim(line);
        }

        if (!current.empty()) current += " ";
        current += line;

        if (!continued) {
            statements.push_back(current);
            current.clear();
        }
    }
    if (in.bad()) {
        throw std::runtime_error("Failed while reading LAMMPS input script: " + path.string());
    }
    if (!current.empty()) statements.push_back(current);
    return statements;
}

} // namespace

std::string OutputScanner::detectUnits(const fs::path& inputScript) {
    for (const auto& stmt : readLogicalLines(inputScript)) {
        auto t = tokenize(stmt);
        if (t.size() >= 2 && t[0] == "units") {
            return t[1];
        }
    }
    return "lj";
}

std::vector<LammpsOutputSpec> OutputScanner::scan(const fs::path& inputScript) {
    std::string units = detectUnits(inputScript);
    std::vector<LammpsOutputSpec> results;

    int aveCounter = 0;
    int chunkCounter = 0;
    int dumpCounter = 0;
    int printCounter = 0;

    for (const auto& stmt : readLogicalLines(inputScript)) {
        auto t = tokenize(stmt);
        if (t.empty()) continue;

        // fix <ID> <group> ave/time Nevery Nrepeat Nfreq <vals...> file <path>
        if (t[0] == "fix" && t.size() >= 8 && t[3] == "ave/time") {
            for (size_t i = 7; i + 1 < t.size(); ++i) {
                if (t[i] == "file") {
                    ++aveCounter;
                    LammpsOutputSpec spec;
                    spec.id = "ave_time_" + std::to_string(aveCounter);
                    spec.kind = OutputKind::AveTime;
                    spec.filePath = t[i + 1];
                    spec.units = units;
                    for (size_t k = 7; k < i; ++k) spec.columns.push_back(t[k]);
                    results.push_back(std::move(spec));
                    break;
                }
            }
        }
        // fix <ID> <group> ave/chunk Nevery Nrepeat Nfreq <chunkID> <vals...> file <path>
        else if (t[0] == "fix" && t.size() >= 9 && t[3] == "ave/chunk") {
            for (size_t i = 8; i + 1 < t.size(); ++i) {
                if (t[i] == "file") {
                    ++chunkCounter;
                    LammpsOutputSpec spec;
                    spec.id = "ave_chunk_" + std::to_string(chunkCounter);
                    spec.kind = OutputKind::AveChunk;
                    spec.filePath = t[i + 1];
                    spec.units = units;
                    results.push_back(std::move(spec));
                    break;
                }
            }
        }
        // dump <ID> <group> <style> <N> <file> ...
        else if (t[0] == "dump" && t.size() >= 6) {
            ++dumpCounter;
            LammpsOutputSpec spec;
            spec.id = "dump_" + std::to_string(dumpCounter);
            spec.kind = OutputKind::Dump;
            spec.filePath = t[5];
            spec.units = units;
            results.push_back(std::move(spec));
        }
        // fix <ID> <group> print <N> "..." file <path>
        else if (t[0] == "fix" && t.size() >= 7 && t[3] == "print") {
            for (size_t i = 6; i + 1 < t.size(); ++i) {
                if (t[i] == "file") {
                    ++printCounter;
                    LammpsOutputSpec spec;
                    spec.id = "print_" + std::to_string(printCounter);
                    spec.kind = OutputKind::Print;
                    spec.filePath = t[i + 1];
                    spec.units = units;
                    results.push_back(std::move(spec));
                    break;
                }
            }
        }
    }

    Logger::debug("OutputScanner found " + std::to_string(results.size()) + " outputs");
    return results;
}