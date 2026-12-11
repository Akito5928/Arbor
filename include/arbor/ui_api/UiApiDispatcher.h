#pragma once
#include "arbor/json/Json.h"
#include "arbor/services/BrowserService.h"
#include "arbor/services/DataServices.h"
#include <set>
#include <string>
namespace arbor::ui_api {
struct UiCallContext { bool trustedUiFrame{false}; bool mainFrame{false}; bool privateMode{false}; std::int64_t profileId{}; WindowId windowId{}; std::uint64_t privateSessionId{}; std::string origin; std::set<std::string,std::less<>> permissions; };
class UiApiDispatcher final {
public:
    UiApiDispatcher(services::BrowserService& browser,services::HistoryService& history,services::BookmarkService& bookmarks,services::SettingsService& settings,services::DownloadService& downloads,services::PermissionManager& permissions);
    [[nodiscard]] std::string Dispatch(std::string_view request,const UiCallContext& context);
private:
    [[nodiscard]] json::Value Error(const json::Value& request,std::string code,std::string message) const;
    [[nodiscard]] bool Allowed(const UiCallContext& context,std::string_view permission) const;
    services::BrowserService& browser_;services::HistoryService& history_;services::BookmarkService& bookmarks_;services::SettingsService& settings_;services::DownloadService& downloads_;services::PermissionManager& permissions_;
};
}
