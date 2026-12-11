#include "arbor/rendering/CompositionContracts.h"

#include <cassert>

int main() {
    using namespace arbor::rendering;

    CompositionPlan plan{
        .contentSurface = {2},
        .uiSurface = {1},
        .windowBounds = {0.0F, 0.0F, 1280.0F, 800.0F},
        .contentClip = {0.0F, 76.0F, 1280.0F, 724.0F},
        .contentZOrder = 0,
        .uiZOrder = 1,
        .uiUsesPremultipliedAlpha = true
    };

    assert(plan.IsValid());

    plan.uiZOrder = 0;
    assert(!plan.IsValid());
    plan.uiZOrder = 1;

    plan.uiUsesPremultipliedAlpha = false;
    assert(!plan.IsValid());
    plan.uiUsesPremultipliedAlpha = true;

    plan.contentClip = {-1.0F, 76.0F, 1280.0F, 724.0F};
    assert(!plan.IsValid());
    plan.contentClip = {0.0F, 76.0F, 1280.0F, 724.0F};

    plan.uiSurface = plan.contentSurface;
    assert(!plan.IsValid());
    return 0;
}
