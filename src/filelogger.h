#ifndef FILELOGGER_H
#define FILELOGGER_H

#include "logger.h"

#include <fstream>


class FileLogger : public Logger {
public:

    explicit FileLogger(const std::string& filename, bool append = true)
    {
        std::ios::openmode mode = std::ios::out;
        mode |= append ? std::ios::app : std::ios::trunc;

        file.open(filename, mode);
        if (!file.is_open()) {
            throw std::runtime_error(std::format("FileLogger: failed to open log file '{}'", filename));
        }
    }

    ~FileLogger() override {
        try {
            file.flush();
            file.close();
        }
        catch (...) {
            // don't throw from destructor
        }
    }

    void flush() {
        std::scoped_lock lock(fileMutex);
        file.flush();
    }

protected:
    void writeLine(std::string_view line) override {
        Logger::writeLine(line);

        std::scoped_lock lock(fileMutex);
        file << line << '\n';

    }

private:
    std::ofstream file;
    std::mutex fileMutex; // separate from base mutex, avoids subtle deadlocks
};

#endif