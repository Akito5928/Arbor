#include "arbor/core/WindowState.h"

namespace arbor {
bool WindowStateStore::AddWindow(const BrowserWindowState& window) {
    if (window.id == 0) return false;
    return windows_.emplace(window.id, window).second;
}

bool WindowStateStore::RemoveWindow(WindowId id) {
    return windows_.erase(id) == 1;
}

const BrowserWindowState* WindowStateStore::FindWindow(WindowId id) const {
    const auto it = windows_.find(id);
    return it == windows_.end() ? nullptr : &it->second;
}

std::size_t WindowStateStore::WindowCount() const noexcept {
    return windows_.size();
}
}
