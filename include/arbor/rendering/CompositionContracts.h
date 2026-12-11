#pragma once

#include "arbor/rendering/SurfaceContracts.h"

#include <cstdint>

namespace arbor::rendering {

struct CompositionPlan final {
    SurfaceId contentSurface{};
    SurfaceId uiSurface{};
    LogicalRect windowBounds{};
    LogicalRect contentClip{};
    std::uint32_t contentZOrder{};
    std::uint32_t uiZOrder{1};
    bool uiUsesPremultipliedAlpha{true};

    [[nodiscard]] bool IsValid() const noexcept;
};

} // namespace arbor::rendering
