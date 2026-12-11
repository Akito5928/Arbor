#include "arbor/rendering/SurfaceContracts.h"

#include <cassert>
#include <limits>

int main() {
    using namespace arbor::rendering;

    SurfaceLayout layout{
        .uiSurface = {1},
        .contentSurface = {2},
        .windowBounds = {0.0F, 0.0F, 1200.0F, 800.0F},
        .contentViewport = {0.0F, 76.0F, 1200.0F, 724.0F},
        .uiVisible = true,
        .contentVisible = true,
        .uiInteractive = true
    };

    assert(layout.IsValid());
    assert(layout.HitTest(10.0F, 20.0F) == InputTarget::BrowserUi);
    assert(layout.HitTest(10.0F, 100.0F) == InputTarget::WebContent);
    assert(layout.HitTest(10.0F, 799.0F) == InputTarget::WebContent);
    assert(layout.HitTest(-1.0F, 100.0F) == InputTarget::None);
    assert(layout.HitTest(10.0F, std::numeric_limits<float>::quiet_NaN()) == InputTarget::None);

    layout.contentVisible = false;
    assert(layout.HitTest(10.0F, 100.0F) == InputTarget::BrowserUi);

    layout.uiInteractive = false;
    assert(layout.HitTest(10.0F, 20.0F) == InputTarget::None);

    layout.contentVisible = true;
    assert(layout.HitTest(10.0F, 100.0F) == InputTarget::WebContent);

    layout.contentSurface = layout.uiSurface;
    assert(!layout.IsValid());
    return 0;
}
