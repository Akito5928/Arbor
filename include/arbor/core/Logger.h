#pragma once

#include <filesystem>
#include <fstream>
#include <mutex>
#include <string_view>

namespace arbor {
enum class LogLevel { Debug, Info, Warning, Error };

class Logger final {
public:
    static Logger& Instance();
    bool Open(const std::filesystem::path& filePath);
    void Write(LogLevel level, std::string_view message);
    void Close();

private:
    Logger() = default;
    std::mutex mutex_;
    std::ofstream stream_;
};
}
