#pragma once
#ifdef CreateWindow
#undef CreateWindow
#endif
#include "arbor/core/BrowserState.h"
#include "arbor/core/WindowState.h"
#include "arbor/rendering/ContentBrowserContracts.h"
#include "arbor/privacy/PrivateSessionManager.h"
#include "arbor/storage/Database.h"
#include <atomic>
#include <optional>
#include <string_view>
#include <functional>
#include <unordered_map>
namespace arbor::services {
[[nodiscard]] bool IsAllowedNavigationUrl(std::string_view url);
struct Profile { ProfileId id{}; std::string name; std::string storagePath; };
class BrowserService final {
public:
    explicit BrowserService(storage::Database& db);
    bool Initialize();
    [[nodiscard]] std::optional<Profile> CreateProfile(std::string name);
    [[nodiscard]] std::optional<BrowserWindowState> CreateWindow(ProfileId profileId, BrowsingMode mode = BrowsingMode::Normal, std::uint64_t privateSessionId = 0);
    [[nodiscard]] std::optional<TabState> CreateTab(WindowId windowId, std::string url = "about:blank");
    bool CloseTab(TabId tabId); bool CloseWindow(WindowId windowId);
    bool Navigate(TabId tabId, std::string url); bool ApplyContentEvent(const rendering::ContentBrowserEvent& event); bool GoBack(TabId tabId); bool GoForward(TabId tabId); bool Reload(TabId tabId); bool SetActiveTab(WindowId windowId, TabId tabId);
    bool MoveTab(TabId tabId, std::size_t newIndex); bool SetTabPinned(TabId tabId, bool pinned); bool SetTabMuted(TabId tabId, bool muted);
    [[nodiscard]] const TabState* FindTab(TabId id) const;
    [[nodiscard]] const BrowserWindowState* FindWindow(WindowId id) const;
    [[nodiscard]] std::vector<TabState> TabsForWindow(WindowId id) const;
    [[nodiscard]] std::vector<BrowserWindowState> Windows() const;
    [[nodiscard]] std::vector<Profile> Profiles() const;
    [[nodiscard]] const privacy::PrivateSessionManager& PrivateSessions() const noexcept { return privateSessions_; }
    [[nodiscard]] std::optional<std::string> PrivateRequestContextKey(WindowId windowId) const;
    void SetPrivateSessionClosedCallback(std::function<void(std::uint64_t)> callback) { privateSessionClosed_ = std::move(callback); }
private:
    storage::Database& db_; WindowStateStore windows_; privacy::PrivateSessionManager privateSessions_;
    struct NavigationHistory { std::vector<std::string> entries; std::size_t index{0}; };
    std::unordered_map<TabId,NavigationHistory> navigation_;
    std::unordered_map<TabId,TabState> tabs_; std::unordered_map<ProfileId,Profile> profiles_;
    std::function<void(std::uint64_t)> privateSessionClosed_;
    std::atomic_uint64_t nextWindow_{1},nextTab_{1},nextBrowser_{1},nextProfile_{1};
};
}
