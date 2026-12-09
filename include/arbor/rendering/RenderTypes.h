#pragma once

#include <cmath>
#include <cstdint>
#include <vector>

namespace arbor::rendering {

// A browser surface has one stable role for its entire lifetime.
enum class SurfaceRole : std::uint8_t {
    BrowserUi,
    WebContent
};

struct PixelSize final {
    std::uint32_t width{};
    std::uint32_t height{};

    [[nodiscard]] constexpr bool IsValid() const noexcept {
        return width > 0 && height > 0 && width <= 16384 && height <= 16384;
    }
};

struct DamageRect final {
    std::int32_t x{};
    std::int32_t y{};
    std::uint32_t width{};
    std::uint32_t height{};

    [[nodiscard]] constexpr bool IsEmpty() const noexcept {
        return width == 0 || height == 0;
    }

    [[nodiscard]] constexpr bool Fits(PixelSize size) const noexcept {
        if (x < 0 || y < 0 || IsEmpty() || !size.IsValid()) {
            return false;
        }
        const auto right = static_cast<std::uint64_t>(x) + width;
        const auto bottom = static_cast<std::uint64_t>(y) + height;
        return right <= size.width && bottom <= size.height;
    }
};

// Describes one immutable frame notification. Pixel buffers and GPU handles
// remain owned by the renderer backend and are deliberately not exposed here.
struct FrameMetadata final {
    std::uint64_t sequence{};
    PixelSize size{};
    float deviceScaleFactor{1.0F};
    bool hasAlpha{};
    std::vector<DamageRect> damage;

    [[nodiscard]] bool IsValid() const noexcept {
        if (sequence == 0 || !size.IsValid() ||
            !std::isfinite(deviceScaleFactor) ||
            deviceScaleFactor <= 0.0F || deviceScaleFactor > 8.0F) {
            return false;
        }
        for (const auto& rect : damage) {
            if (!rect.Fits(size)) {
                return false;
            }
        }
        return true;
    }
};

} // namespace arbor::rendering
