# Phase 4 — Per-Monitor DPI and Surface Geometry

**Status:** implementation milestone; requires Windows runtime validation.

## Goal

Make the Phase 3 DirectComposition surface follow the actual client-area geometry across monitor DPI changes and window resizing.

## Implementation

- Opt the Windows process into Per-Monitor V2 DPI awareness before creating windows.
- Derive the toolbar height from the current window DPI (76 logical pixels at 96 DPI).
- Handle `WM_DPICHANGED`, apply the recommended window rectangle, and update the DirectComposition visual's vertical offset.
- Recompute the CEF view size after DPI transitions so the browser surface remains below the toolbar.
- Keep the native toolbar and browser surface in the same physical-pixel coordinate space.

## Validation

1. Build on the Windows CI workflow.
2. Launch on a 100% DPI monitor, then move the window to a 125%, 150%, or 200% monitor.
3. Confirm the toolbar remains correctly sized and the web surface starts immediately below it.
4. Resize and maximize/restore repeatedly; check for clipped content, stale dimensions, or black bands.
5. Verify mouse and wheel input still target the visible page coordinates.

## Boundaries

This phase does not yet add independent UI and web-content surfaces, multiple CEF browser instances, device-loss recreation, or a full GPU compositor. Those remain separate engineering milestones.
