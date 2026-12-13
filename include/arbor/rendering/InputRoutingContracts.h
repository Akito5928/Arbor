#pragma once

#include "arbor/rendering/SurfaceContracts.h"

#include <cstdint>

namespace arbor::rendering {

enum class InputEventKind : std::uint8_t {
    Pointer,
    Wheel,
    Keyboard,
    TextInput,
    Ime,
    Accessibility
};

struct InputRoute final {
    InputTarget target{InputTarget::None};
    bool updatesFocus{};
    [[nodiscard]] constexpr bool IsRoutable() const noexcept {
        return target != InputTarget::None;
    }
};

class InputRoutingState final {
public:
    [[nodiscard]] InputRoute RoutePointer(const SurfaceLayout& layout, float x, float y) noexcept;
    [[nodiscard]] InputRoute RouteWheel(const SurfaceLayout& layout, float x, float y) const noexcept;
    [[nodiscard]] InputRoute RouteFocused(InputEventKind kind) const noexcept;
    void SetFocusedTarget(InputTarget target) noexcept;
    void ClearFocus() noexcept;
    [[nodiscard]] InputTarget FocusedTarget() const noexcept { return focused_; }

private:
    InputTarget focused_{InputTarget::None};
};

} // namespace arbor::rendering
