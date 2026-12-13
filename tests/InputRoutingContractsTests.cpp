#include "arbor/rendering/InputRoutingContracts.h"

#include <cassert>

int main() {
    using namespace arbor::rendering;

    const SurfaceLayout layout{
        .uiSurface = {1},
        .contentSurface = {2},
        .windowBounds = {0.0F, 0.0F, 1200.0F, 800.0F},
        .contentViewport = {0.0F, 76.0F, 1200.0F, 724.0F},
        .uiVisible = true,
        .contentVisible = true,
        .uiInteractive = true
    };

    InputRoutingState routing;
    assert(routing.RouteFocused(InputEventKind::Keyboard).target == InputTarget::None);

    const auto toolbar = routing.RoutePointer(layout, 30.0F, 30.0F);
    assert(toolbar.target == InputTarget::BrowserUi);
    assert(toolbar.updatesFocus);
    assert(routing.FocusedTarget() == InputTarget::BrowserUi);
    assert(routing.RouteFocused(InputEventKind::Keyboard).target == InputTarget::BrowserUi);
    assert(routing.RouteFocused(InputEventKind::Ime).target == InputTarget::BrowserUi);

    const auto page = routing.RoutePointer(layout, 30.0F, 100.0F);
    assert(page.target == InputTarget::WebContent);
    assert(routing.FocusedTarget() == InputTarget::WebContent);
    assert(routing.RouteFocused(InputEventKind::Keyboard).target == InputTarget::WebContent);
    assert(routing.RouteFocused(InputEventKind::TextInput).target == InputTarget::WebContent);

    const auto wheel = routing.RouteWheel(layout, 30.0F, 30.0F);
    assert(wheel.target == InputTarget::BrowserUi);
    assert(!wheel.updatesFocus);
    assert(routing.FocusedTarget() == InputTarget::WebContent);

    assert(!routing.RouteWheel(layout, -1.0F, -1.0F).IsRoutable());
    routing.ClearFocus();
    assert(routing.RouteFocused(InputEventKind::Keyboard).target == InputTarget::None);

    routing.SetFocusedTarget(InputTarget::BrowserUi);
    assert(routing.RouteFocused(InputEventKind::Accessibility).target == InputTarget::BrowserUi);
    return 0;
}
