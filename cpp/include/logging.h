#pragma once

#include <string>
#include <memory>
#include <iostream>
#include <fstream>
#include <chrono>
#include <sstream>

/**
 * Logging levels
 */
enum class LogLevel {
    DEBUG = 0,
    INFO = 1,
    WARNING = 2,
    ERROR = 3,
    CRITICAL = 4
};

/**
 * Centralized logging system
 * Supports both console and file output with configurable log levels
 */
class Logger {
public:
    static Logger& getInstance();

    // Initialize logging
    void initialize(LogLevel level, const std::string& logFilePath = "");

    // Log messages
    void debug(const std::string& message);
    void info(const std::string& message);
    void warning(const std::string& message);
    void error(const std::string& message);
    void critical(const std::string& message);

    // Set log level
    void setLevel(LogLevel level);

    // Stream-based logging (for formatted messages)
    template<typename T>
    Logger& operator<<(const T& value) {
        logStream << value;
        return *this;
    }

    // Flush the stream
    void flush();

private:
    Logger();
    ~Logger();

    void log(LogLevel level, const std::string& message);
    std::string formatMessage(LogLevel level, const std::string& message);
    std::string levelToString(LogLevel level);
    std::string getCurrentTimestamp();

    LogLevel currentLevel;
    std::ofstream logFile;
    std::ostringstream logStream;
    bool fileEnabled;

    // Prevent copying
    Logger(const Logger&) = delete;
    Logger& operator=(const Logger&) = delete;
};

// Global logging functions for convenience
#define LOG_DEBUG(msg) Logger::getInstance().debug(msg)
#define LOG_INFO(msg) Logger::getInstance().info(msg)
#define LOG_WARNING(msg) Logger::getInstance().warning(msg)
#define LOG_ERROR(msg) Logger::getInstance().error(msg)
#define LOG_CRITICAL(msg) Logger::getInstance().critical(msg)
