#ifndef LOGGER_H
#define LOGGER_H

#include <chrono>
#include <format>
#include <fstream>
#include <iostream>
#include <mutex>
#include <stdexcept>
#include <string>
#include <string_view>

class Logger {
public:
    enum class Level {
        Debug = 0,
        Info = 1,
        Warning = 2,
        Error = 3
    };

    Logger() = default;
    virtual ~Logger() = default;

    Logger& WithTimestamp() {
        includeTimestamp = true;
        return *this;
    }

    Logger& WithMinLevel(Level level) {
        minLevel = level;
        return *this;
    }

    void debug(std::string_view msg) { log(Level::Debug, msg); }
    void info(std::string_view msg) { log(Level::Info, msg); }
    void warning(std::string_view msg) { log(Level::Warning, msg); }
    void error(std::string_view msg) { log(Level::Error, msg); }

    template <typename... Args>
    void debugf(std::format_string<Args...> fmt, Args&&... args) {
        log(Level::Debug, std::format(fmt, std::forward<Args>(args)...));
    }

    template <typename... Args>
    void infof(std::format_string<Args...> fmt, Args&&... args) {
        log(Level::Info, std::format(fmt, std::forward<Args>(args)...));
    }

    template <typename... Args>
    void warningf(std::format_string<Args...> fmt, Args&&... args) {
        log(Level::Warning, std::format(fmt, std::forward<Args>(args)...));
    }

    template <typename... Args>
    void errorf(std::format_string<Args...> fmt, Args&&... args) {
        log(Level::Error, std::format(fmt, std::forward<Args>(args)...));
    }

protected:
    virtual void writeLine(std::string_view line) {
        std::cout << line << '\n';
    }

private:
    bool includeTimestamp = false;
    Level minLevel = Level::Debug;
    std::mutex outputMutex;

    static constexpr const char* levelToString(Level level) {
        switch (level) {
        case Level::Debug:   return "[DEBUG]";
        case Level::Info:    return "[INFO]";
        case Level::Warning: return "[WARNING]";
        case Level::Error:   return "[ERROR]";
        }
        return "[UNKNOWN]";
    }

    bool shouldLog(Level level) const {
        return static_cast<int>(level) >= static_cast<int>(minLevel);
    }

    static std::string timestampNow() {
        using namespace std::chrono;

        const auto now = system_clock::now();
        const auto secs = floor<seconds>(now);
        const auto ms = duration_cast<milliseconds>(now - secs).count();

        // Example: 2026-01-31 10:18:42.312
        return std::format("{:%Y-%m-%d %H:%M:%S}.{:03}", secs, ms);
    }

    void log(Level level, std::string_view msg) {
        if (!shouldLog(level)) {
            return;
        }

        const char* levelStr = levelToString(level);

        std::string line;
        if (includeTimestamp) {
            line = std::format("[{}] {} {}", timestampNow(), levelStr, msg);
        }
        else {
            line = std::format("{} {}", levelStr, msg);
        }

        std::scoped_lock lock(outputMutex);
        writeLine(line);
    }
};

#endif