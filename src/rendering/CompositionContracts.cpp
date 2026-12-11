#include "arbor/rendering/CompositionContracts.h"

namespace arbor::rendering {

bool CompositionPlan::IsValid() const noexcept {
    if (!contentSurface.IsValid() || !uiSurface.IsValid() ||
        contentSurface == uiSurface || !windowBounds.IsValid() ||
        !contentClip.IsValid() || !uiUsesPremultipliedAlpha ||
        contentZOrder >= uiZOrder) {
        return false;
    }

    return contentClip.x >= windowBounds.x &&
           contentClip.y >= windowBounds.y &&
           contentClip.x + contentClip.width <= windowBounds.x + windowBounds.width &&
           contentClip.y + contentClip.height <= windowBounds.y + windowBounds.height;
}

} // namespace arbor::rendering
