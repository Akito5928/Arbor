#include "arbor/core/PortablePaths.h"

namespace arbor {
RuntimePaths PortablePaths::FromExecutable(const std::filesystem::path& executablePath) {
    RuntimePaths paths;
    paths.applicationDirectory = executablePath.parent_path();
    paths.dataDirectory = paths.applicationDirectory / "data";
    paths.profilesDirectory = paths.dataDirectory / "profiles";
    paths.uiPacksDirectory = paths.applicationDirectory / "ui_packs";
    paths.logsDirectory = paths.applicationDirectory / "logs";
    paths.temporaryDirectory = paths.dataDirectory / "temporary";
    return paths;
}

RuntimePaths PortablePaths::FromCurrentDirectory() {
    return FromExecutable(std::filesystem::current_path() / "Arbor.exe");
}
}
