#include "arbor/rendering/InputRoutingContracts.h"

namespace arbor::rendering {

InputRoute InputRoutingState::RoutePointer(const SurfaceLayout& layout, float x, float y) noexcept {
    const auto target = layout.HitTest(x, y);
    if (target == InputTarget::None) {
        return {};
    }
    focused_ = target;
    return {target, true};
}

InputRoute InputRoutingState::RouteWheel(const SurfaceLayout& layout, float x, float y) const noexcept {
    const auto target = layout.HitTest(x, y);
    return {target, false};
}

InputRoute InputRoutingState::RouteFocused(InputEventKind kind) const noexcept {
    switch (kind) {
    case InputEventKind::Keyboard:
    case InputEventKind::TextInput:
    case InputEventKind::Ime:
    case InputEventKind::Accessibility:
        return {focused_, false};
    case InputEventKind::Pointer:
    case InputEventKind::Wheel:
        return {};
    }
    return {};
}

void InputRoutingState::SetFocusedTarget(InputTarget target) noexcept {
    focused_ = target;
}

void InputRoutingState::ClearFocus() noexcept {
    focused_ = InputTarget::None;
}

} // namespace arbor::rendering
