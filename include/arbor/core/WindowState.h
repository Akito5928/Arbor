#pragma once

#include "arbor/core/BrowserState.h"

#include <optional>
#include <unordered_map>

namespace arbor {
class WindowStateStore final {
public:
    bool AddWindow(const BrowserWindowState& window);
    bool RemoveWindow(WindowId id);
    [[nodiscard]] const BrowserWindowState* FindWindow(WindowId id) const;
    [[nodiscard]] std::size_t WindowCount() const noexcept;
    [[nodiscard]] const std::unordered_map<WindowId, BrowserWindowState>& All() const noexcept { return windows_; }

private:
    std::unordered_map<WindowId, BrowserWindowState> windows_;
};
}
