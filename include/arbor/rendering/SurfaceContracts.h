#pragma once

#include "arbor/rendering/RenderTypes.h"

#include <cstdint>

namespace arbor::rendering {

// Stable, platform-neutral identity. Zero is reserved as "no surface".
struct SurfaceId final {
    std::uint64_t value{};
    [[nodiscard]] constexpr bool IsValid() const noexcept { return value != 0; }
    friend constexpr bool operator==(SurfaceId, SurfaceId) noexcept = default;
};

struct LogicalRect final {
    float x{};
    float y{};
    float width{};
    float height{};

    [[nodiscard]] bool IsValid() const noexcept;
    [[nodiscard]] bool Contains(float pointX, float pointY) const noexcept;
};

enum class InputTarget : std::uint8_t { None, BrowserUi, WebContent };

struct SurfaceLayout final {
    SurfaceId uiSurface{};
    SurfaceId contentSurface{};
    LogicalRect windowBounds{};
    LogicalRect contentViewport{};
    bool uiVisible{true};
    bool contentVisible{true};
    bool uiInteractive{true};

    [[nodiscard]] bool IsValid() const noexcept;
    [[nodiscard]] InputTarget HitTest(float x, float y) const noexcept;
};

} // namespace arbor::rendering
