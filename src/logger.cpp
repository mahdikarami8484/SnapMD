#include "logger.h"
#include <chrono>
#include <ctime>
#include <iomanip>
#include <iostream>
#include <sstream>

LogLevel Logger::currentLevel = LogLevel::INFO;
bool Logger::useColors = true;

namespace {
    const std::string COLOR_RESET  = "\033[0m";
    const std::string COLOR_GRAY   = "\033[90m"; 
    const std::string COLOR_GREEN  = "\033[32m"; 
    const std::string COLOR_CYAN   = "\033[36m"; 
    const std::string COLOR_YELLOW = "\033[33m"; 
    const std::string COLOR_RED    = "\033[31m"; 
    const std::string COLOR_MAGENTA = "\033[35m";
}

void Logger::setLevel(LogLevel level) {
    currentLevel = level;
}

void Logger::enableColors(bool enabled) {
    useColors = enabled;
}

std::string Logger::getTimestamp() {
    auto now = std::chrono::system_clock::now();
    std::time_t nowTime = std::chrono::system_clock::to_time_t(now);
    std::tm localTm{};
#ifdef _WIN32
    localtime_s(&localTm, &nowTime);
#else
    localtime_r(&nowTime, &localTm);
#endif
    std::ostringstream oss;
    oss << std::put_time(&localTm, "%H:%M:%S");
    return oss.str();
}

std::string Logger::levelToString(LogLevel level) {
    switch (level) {
        case LogLevel::DEBUG: return "DEBUG";
        case LogLevel::INFO:  return "INFO ";
        case LogLevel::WARN:  return "WARN ";
        case LogLevel::ERROR: return "ERROR";
    }
    return "INFO ";
}

std::string Logger::levelToColor(LogLevel level) {
    switch (level) {
        case LogLevel::DEBUG: return COLOR_GRAY;
        case LogLevel::INFO:  return COLOR_CYAN;
        case LogLevel::WARN:  return COLOR_YELLOW;
        case LogLevel::ERROR: return COLOR_RED;
    }
    return COLOR_RESET;
}

void Logger::log(LogLevel level, const std::string& message) {
    if (level < currentLevel) {
        return;
    }

    std::ostream& out = (level == LogLevel::ERROR || level == LogLevel::WARN)
                            ? std::cerr
                            : std::cout;

    if (useColors) {
        out << COLOR_MAGENTA << "[SnapMD] "
            << COLOR_GRAY << "[" << getTimestamp() << "] "
            << levelToColor(level) << "[" << levelToString(level) << "] "
            << COLOR_RESET << message << "\n";
    } else {
        out << "[SnapMD] [" << getTimestamp() << "] "
            << "[" << levelToString(level) << "] "
            << message << "\n";
    }
}

void Logger::debug(const std::string& message) {
    log(LogLevel::DEBUG, message);
}

void Logger::info(const std::string& message) {
    log(LogLevel::INFO, message);
}

void Logger::warn(const std::string& message) {
    log(LogLevel::WARN, message);
}

void Logger::error(const std::string& message) {
    log(LogLevel::ERROR, message);
}

void Logger::success(const std::string& message) {
    if (LogLevel::INFO < currentLevel) {
        return;
    }
    if (useColors) {
        std::cout << COLOR_MAGENTA << "[SnapMD] "
                  << COLOR_GRAY << "[" << getTimestamp() << "] "
                  << COLOR_GREEN << "[ OK  ] "
                  << COLOR_RESET << message << "\n";
    } else {
        std::cout << "[SnapMD] [" << getTimestamp() << "] [ OK  ] " << message << "\n";
    }
}

void Logger::raw(const std::string& text, bool highlight) {
    if (useColors && highlight) {
        std::cout << COLOR_MAGENTA << text << COLOR_RESET;
    } else {
        std::cout << text;
    }
}
