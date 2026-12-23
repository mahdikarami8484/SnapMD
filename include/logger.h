#pragma once

#include <string>

enum class LogLevel {
    DEBUG,
    INFO,
    WARN,
    ERROR
};

class Logger {
private:
    static LogLevel currentLevel;
    static bool useColors;

    static std::string getTimestamp();
    static std::string levelToString(LogLevel level);
    static std::string levelToColor(LogLevel level);
    static void log(LogLevel level, const std::string& message);

public:
    static void setLevel(LogLevel level);

    static void enableColors(bool enabled);

    static void debug(const std::string& message);
    static void info(const std::string& message);
    static void warn(const std::string& message);
    static void error(const std::string& message);
    static void success(const std::string& message);
    static void raw(const std::string& text, bool highlight = false);
};