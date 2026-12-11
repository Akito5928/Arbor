#include "arbor/rendering/SurfaceContracts.h"

#include <cmath>

namespace arbor::rendering {

bool LogicalRect::IsValid() const noexcept {
    return std::isfinite(x) && std::isfinite(y) &&
           std::isfinite(width) && std::isfinite(height) &&
           width > 0.0F && height > 0.0F;
}

bool LogicalRect::Contains(float pointX, float pointY) const noexcept {
    return IsValid() && std::isfinite(pointX) && std::isfinite(pointY) &&
           pointX >= x && pointY >= y &&
           pointX < x + width && pointY < y + height;
}

bool SurfaceLayout::IsValid() const noexcept {
    return uiSurface.IsValid() && contentSurface.IsValid() &&
           uiSurface != contentSurface && windowBounds.IsValid() &&
           contentViewport.IsValid() &&
           contentViewport.x >= windowBounds.x &&
           contentViewport.y >= windowBounds.y &&
           contentViewport.x + contentViewport.width <= windowBounds.x + windowBounds.width &&
           contentViewport.y + contentViewport.height <= windowBounds.y + windowBounds.height;
}

InputTarget SurfaceLayout::HitTest(float x, float y) const noexcept {
    if (!std::isfinite(x) || !std::isfinite(y) || !windowBounds.Contains(x, y)) {
        return InputTarget::None;
    }
    // UI is topmost. Its interactive chrome owns input outside the page viewport.
    if (uiVisible && uiInteractive &&
        (!contentVisible || !contentViewport.Contains(x, y))) {
        return InputTarget::BrowserUi;
    }
    if (contentVisible && contentViewport.Contains(x, y)) {
        return InputTarget::WebContent;
    }
    if (uiVisible && uiInteractive) {
        return InputTarget::BrowserUi;
    }
    return InputTarget::None;
}

} // namespace arbor::rendering
