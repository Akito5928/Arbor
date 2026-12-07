#pragma once
#include "arbor/json/Json.h"
#include "arbor/storage/Database.h"
#include <filesystem>
#include <optional>
#include <set>
#include <string>
#include <vector>
namespace arbor::ui_pack {
struct UiPackManifest { std::string id,name,version,arborVersion,uiApiVersion,entry; std::set<std::string,std::less<>> permissions; };
struct UiPackInfo { UiPackManifest manifest; std::filesystem::path directory; bool enabled{false}; std::set<std::string,std::less<>> grantedPermissions; };
class UiPackManager final {
public:
    UiPackManager(std::filesystem::path root,storage::Database& db);
    [[nodiscard]] std::optional<UiPackInfo> InstallArchive(const std::filesystem::path& archive,std::string* error=nullptr);
    [[nodiscard]] std::optional<UiPackInfo> ValidateDirectory(const std::filesystem::path& directory,std::string* error=nullptr) const;
    bool Enable(std::string_view id,const std::set<std::string,std::less<>>& userApprovedPermissions); bool Disable(std::string_view id);
    [[nodiscard]] std::vector<UiPackInfo> Installed() const;
    [[nodiscard]] std::optional<UiPackInfo> Active() const;
    [[nodiscard]] static bool IsSafeRelativePath(std::string_view path);
private: std::filesystem::path root_;storage::Database& db_;
};
}
