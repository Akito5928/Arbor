#pragma once

#include <filesystem>

namespace arbor {
struct RuntimePaths {
    std::filesystem::path applicationDirectory;
    std::filesystem::path dataDirectory;
    std::filesystem::path profilesDirectory;
    std::filesystem::path uiPacksDirectory;
    std::filesystem::path logsDirectory;
    std::filesystem::path temporaryDirectory;
};

class PortablePaths final {
public:
    static RuntimePaths FromExecutable(const std::filesystem::path& executablePath);
    static RuntimePaths FromCurrentDirectory();
};
}
