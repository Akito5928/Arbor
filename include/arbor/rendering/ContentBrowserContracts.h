#pragma once

#include "arbor/core/Ids.h"

#include <cstdint>
#include <string>
#include <string_view>

namespace arbor::rendering {

enum class ContentEventKind { AddressChanged, TitleChanged, LoadingStarted, LoadingEnded, LoadFailed };

struct ContentBrowserBinding {
    TabId tabId{};
    BrowserId browserId{};
    std::uint64_t generation{};

    [[nodiscard]] bool IsValid() const noexcept {
        return tabId != 0 && browserId != 0 && generation != 0;
    }
};

struct ContentBrowserEvent {
    ContentBrowserBinding binding;
    ContentEventKind kind{ContentEventKind::AddressChanged};
    std::string value;
    int errorCode{};

    [[nodiscard]] bool IsValid() const noexcept;
};

class ActiveContentBinding final {
public:
    [[nodiscard]] bool Bind(TabId tabId, BrowserId browserId) noexcept;
    [[nodiscard]] bool Unbind(BrowserId browserId) noexcept;
    [[nodiscard]] bool Accepts(const ContentBrowserBinding& binding) const noexcept;
    [[nodiscard]] const ContentBrowserBinding& Current() const noexcept { return current_; }
    [[nodiscard]] bool IsBound() const noexcept { return current_.IsValid(); }

private:
    ContentBrowserBinding current_{};
    std::uint64_t nextGeneration_{1};
};

[[nodiscard]] bool IsSafeContentAddress(std::string_view address) noexcept;

} // namespace arbor::rendering
