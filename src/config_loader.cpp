#include "config_loader.h"
#include <algorithm>
#include <cctype>
#include <charconv>
#include <fstream>
#include <stdexcept>
#include <string>

namespace {

std::string trim(const std::string& s) {
    auto start = s.find_first_not_of(" \t\r\n");
    if (start == std::string::npos) {
        return "";
    }
    auto end = s.find_last_not_of(" \t\r\n");
    return s.substr(start, end - start + 1);
}

std::string stripComment(const std::string& line) {
    bool inSingle = false;
    bool inDouble = false;
    for (std::size_t i = 0; i < line.size(); ++i) {
        char c = line[i];
        if (c == '\'' && !inDouble) {
            inSingle = !inSingle;
        } else if (c == '"' && !inSingle) {
            inDouble = !inDouble;
        } else if (c == '#' && !inSingle && !inDouble) {
            return line.substr(0, i);
        }
    }
    return line;
}

std::string unquote(const std::string& val) {
    if (val.size() >= 2 &&
        ((val.front() == '"' && val.back() == '"') ||
         (val.front() == '\'' && val.back() == '\''))) {
        return val.substr(1, val.size() - 2);
    }
    return val;
}

std::string toLower(std::string s) {
    std::transform(s.begin(), s.end(), s.begin(),
                   [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    return s;
}

bool parseBool(const std::string& raw, const std::string& key) {
    std::string v = toLower(unquote(trim(raw)));
    if (v == "true" || v == "yes" || v == "1" || v == "on") {
        return true;
    }
    if (v == "false" || v == "no" || v == "0" || v == "off") {
        return false;
    }
    throw std::runtime_error("Invalid boolean value for '" + key + "': " + raw);
}

int parsePositiveInt(const std::string& raw, const std::string& key,
                     std::size_t lineNumber) {
    int value = 0;
    const auto parsed = std::from_chars(raw.data(), raw.data() + raw.size(), value);
    if (raw.empty() || parsed.ec != std::errc{} ||
        parsed.ptr != raw.data() + raw.size() || value <= 0) {
        throw std::runtime_error("Invalid positive integer for '" + key +
                                 "' at line " + std::to_string(lineNumber) + ": " + raw);
    }
    return value;
}

ComputeBackend parseBackend(const std::string& raw) {
    std::string v = toLower(unquote(trim(raw)));
    if (v == "cpu") {
        return ComputeBackend::CPU;
    }
    if (v == "gpu") {
        return ComputeBackend::GPU;
    }
    throw std::runtime_error("Invalid hardware.backend value: " + raw);
}

LogLevel parseLogLevel(const std::string& raw) {
    std::string v = toLower(unquote(trim(raw)));
    if (v == "debug") return LogLevel::DEBUG;
    if (v == "info")  return LogLevel::INFO;
    if (v == "warn" || v == "warning") return LogLevel::WARN;
    if (v == "error") return LogLevel::ERROR;
    throw std::runtime_error("Invalid logging.level value: " + raw);
}

} // namespace

SnapMDConfig ConfigLoader::loadFromFile(const std::filesystem::path& filePath) {
    std::error_code ec;
    if (!std::filesystem::is_regular_file(filePath, ec) || ec) {
        throw std::runtime_error("Config file is not a readable regular file: " +
                                 filePath.string());
    }
    std::ifstream file(filePath);
    if (!file.is_open()) {
        throw std::runtime_error("Failed to open config file: " + filePath.string());
    }

    std::string binaryPath = "lmp";
    ComputeBackend backend = ComputeBackend::CPU;
    int mpiRanks = 4;
    int gpuCount = 1;
    bool gpuNeigh = true;

    LogLevel logLevel = LogLevel::INFO;
    bool logColors = true;

    std::string section;
    std::string line;
    std::size_t lineNumber = 0;

    while (std::getline(file, line)) {
        ++lineNumber;
        std::string clean = trim(stripComment(line));
        if (clean.empty()) {
            continue;
        }

        const auto indentationEnd = line.find_first_not_of(' ');
        if (indentationEnd != std::string::npos && line[indentationEnd] == '\t') {
            throw std::runtime_error("Tabs are not supported for YAML indentation at line " +
                                     std::to_string(lineNumber));
        }
        const auto firstContent = line.find_first_not_of(" \t");
        auto colonPos = clean.find(':');
        if (colonPos == std::string::npos) {
            throw std::runtime_error("YAML syntax error at line " + std::to_string(lineNumber));
        }

        std::string key = trim(clean.substr(0, colonPos));
        std::string value = trim(clean.substr(colonPos + 1));
        if (key.empty()) {
            throw std::runtime_error("Empty YAML key at line " + std::to_string(lineNumber));
        }
        const bool indented = firstContent != 0;

        if (value.empty()) {
            if (indented) {
                throw std::runtime_error("Unexpected nested YAML section at line " +
                                         std::to_string(lineNumber));
            }
            section = toLower(key);
            continue;
        }

        if (!indented) {
            section.clear();
        } else if (section.empty()) {
            throw std::runtime_error("YAML key outside a supported section at line " +
                                     std::to_string(lineNumber));
        }

        if ((value.front() == '\'' && (value.size() < 2 || value.back() != '\'')) ||
            (value.front() == '"' && (value.size() < 2 || value.back() != '"')) ||
            ((value.back() == '\'' || value.back() == '"') && value.front() != value.back())) {
            throw std::runtime_error("Unterminated quoted value at line " +
                                     std::to_string(lineNumber));
        }
        value = unquote(value);

        if (section == "hardware") {
            if (key == "lmp_binary") {
                if (value.empty()) {
                    throw std::runtime_error("Empty hardware.lmp_binary at line " +
                                             std::to_string(lineNumber));
                }
                binaryPath = value;
            } else if (key == "backend") {
                backend = parseBackend(value);
            } else if (key == "mpi_ranks") {
                mpiRanks = parsePositiveInt(value, key, lineNumber);
            } else if (key == "gpu_count") {
                gpuCount = parsePositiveInt(value, key, lineNumber);
            } else if (key == "gpu_neigh") {
                gpuNeigh = parseBool(value, key);
            } else {
                Logger::warn("Unknown key in hardware section: " + key);
            }
        } else if (section == "logging") {
            if (key == "level") {
                logLevel = parseLogLevel(value);
            } else if (key == "colors") {
                logColors = parseBool(value, key);
            } else {
                Logger::warn("Unknown key in logging section: " + key);
            }
        } else {
            Logger::warn("Ignoring unknown YAML key outside section: " + key);
        }

    }
    if (file.bad()) {
        throw std::runtime_error("Error reading config file: " + filePath.string());
    }

    SnapMDConfig config;
    config.hardware = HardwareConfig(binaryPath, backend, mpiRanks, gpuCount, gpuNeigh);
    config.logLevel = logLevel;
    config.logColors = logColors;

    Logger::debug("Loaded YAML config from: " + filePath.string());
    return config;
}

void ConfigLoader::applyLogging(const SnapMDConfig& config) {
    Logger::setLevel(config.logLevel);
    Logger::enableColors(config.logColors);
}

bool ConfigLoader::exists(const std::filesystem::path& filePath) {
    std::error_code ec;
    const bool present = std::filesystem::exists(filePath, ec);
    if (ec) {
        throw std::runtime_error("Failed to inspect config path '" + filePath.string() +
                                 "': " + ec.message());
    }
    Logger::debug("Config exists check (" + filePath.string() + "): " +
                  (present ? "true" : "false"));
    return present;
}

bool ConfigLoader::createDefault(const std::filesystem::path& filePath, bool overwrite) {
    if (exists(filePath) && !overwrite) {
        Logger::warn("Config file already exists: " + filePath.string());
        return false;
    }

    std::error_code ec;
    if (filePath.has_parent_path()) {
        std::filesystem::create_directories(filePath.parent_path(), ec);
        if (ec) {
            Logger::error("Failed to create config directory '" +
                          filePath.parent_path().string() + "': " + ec.message());
            return false;
        }
    }

    std::ofstream out(filePath);
    if (!out.is_open()) {
        Logger::error("Failed to create config file: " + filePath.string());
        return false;
    }

    out << "hardware:\n"
        << "  lmp_binary: \"lmp\"\n"
        << "  backend: cpu        # cpu | gpu\n"
        << "  mpi_ranks: 4\n"
        << "  gpu_count: 1\n"
        << "  gpu_neigh: true\n\n"
        << "logging:\n"
        << "  level: info         # debug | info | warn | error\n"
        << "  colors: true\n";

    out.flush();
    if (!out.good()) {
        Logger::error("Error writing default config file: " + filePath.string());
        return false;
    }

    Logger::success("Created default config file: " + filePath.string());
    return true;
}