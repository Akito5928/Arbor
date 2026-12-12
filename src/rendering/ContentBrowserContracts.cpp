#include "arbor/rendering/ContentBrowserContracts.h"

namespace arbor::rendering {

bool ContentBrowserEvent::IsValid() const noexcept {
    if (!binding.IsValid()) return false;
    if (kind == ContentEventKind::AddressChanged) return IsSafeContentAddress(value);
    if (kind == ContentEventKind::TitleChanged) return value.size() <= 4096;
    return value.size() <= 8192;
}

bool ActiveContentBinding::Bind(TabId tabId, BrowserId browserId) noexcept {
    if (tabId == 0 || browserId == 0 || nextGeneration_ == 0) return false;
    current_ = ContentBrowserBinding{tabId, browserId, nextGeneration_++};
    return true;
}

bool ActiveContentBinding::Unbind(BrowserId browserId) noexcept {
    if (!IsBound() || current_.browserId != browserId) return false;
    current_ = {};
    return true;
}

bool ActiveContentBinding::Accepts(const ContentBrowserBinding& binding) const noexcept {
    return IsBound() && binding.IsValid() &&
        current_.tabId == binding.tabId &&
        current_.browserId == binding.browserId &&
        current_.generation == binding.generation;
}

bool IsSafeContentAddress(std::string_view address) noexcept {
    if (address.empty() || address.size() > 8192) return false;
    for (unsigned char c : address) if (c < 0x20 || c == 0x7f) return false;
    return address.starts_with("https://") || address.starts_with("http://") ||
        address == "about:blank";
}

} // namespace arbor::rendering
