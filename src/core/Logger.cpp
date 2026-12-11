#include "arbor/core/Logger.h"

#include <chrono>
#include <iomanip>
#include <iostream>
#include <sstream>

namespace arbor {
namespace {
const char* ToString(LogLevel level) {
    switch (level) {
    case LogLevel::Debug: return "DEBUG";
    case LogLevel::Info: return "INFO";
    case LogLevel::Warning: return "WARN";
    case LogLevel::Error: return "ERROR";
    }
    return "UNKNOWN";
}
}

Logger& Logger::Instance() {
    static Logger logger;
    return logger;
}

bool Logger::Open(const std::filesystem::path& filePath) {
    std::scoped_lock lock(mutex_);
    std::error_code error;
    std::filesystem::create_directories(filePath.parent_path(), error);
    if (error) return false;
    stream_.open(filePath, std::ios::app);
    return stream_.is_open();
}

void Logger::Write(LogLevel level, std::string_view message) {
    const auto now = std::chrono::system_clock::now();
    const auto time = std::chrono::system_clock::to_time_t(now);
    std::tm localTime{};
#ifdef _WIN32
    localtime_s(&localTime, &time);
#else
    localtime_r(&time, &localTime);
#endif
    std::scoped_lock lock(mutex_);
    std::ostringstream formatted;
    formatted << "[" << std::put_time(&localTime, "%Y-%m-%d %H:%M:%S") << "][" << ToString(level) << "] " << message;
    const auto line = formatted.str();
    if (stream_.is_open()) {
        stream_ << line << '\n';
        stream_.flush();
    }
    if (level == LogLevel::Error || level == LogLevel::Warning) std::cerr << line << '\n';
}

void Logger::Close() {
    std::scoped_lock lock(mutex_);
    if (stream_.is_open()) stream_.close();
}
}
