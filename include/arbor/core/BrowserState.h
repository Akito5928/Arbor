#pragma once

#include "arbor/core/Ids.h"

#include <string>
#include <vector>

namespace arbor {
enum class BrowsingMode { Normal, Private };
enum class TabLoadState { Idle, Loading, Loaded, Failed };

struct TabState {
    TabId id{};
    WindowId windowId{};
    ProfileId profileId{};
    BrowserId browserId{};
    std::string url{"about:blank"};
    std::string title{"New Tab"};
    TabLoadState loadState{TabLoadState::Idle};
    bool isPinned{false};
    bool isMuted{false};
};

struct BrowserWindowState {
    WindowId id{};
    BrowsingMode mode{BrowsingMode::Normal};
    ProfileId profileId{};
    std::uint64_t privateSessionId{};
    std::vector<TabId> tabOrder;
    TabId activeTabId{};
};
}
