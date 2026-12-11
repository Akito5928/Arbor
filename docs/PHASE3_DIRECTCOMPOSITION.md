# Phase 3 — DirectComposition GPU Presentation

**Status:** implementation milestone; requires Windows runtime validation.

## Goal

Move the normal accelerated OSR frame path from CPU readback and Win32 DIB painting to a D3D11 composition swap chain presented by DirectComposition.

## Implementation

- Creates a DirectComposition device, HWND target, and visual on the same D3D11 device used for CEF shared-texture access.
- Creates a two-buffer BGRA8 flip-sequential swap chain for composition when the first compatible accelerated frame arrives.
- Copies the CEF callback-scoped shared texture into the swap-chain back buffer and presents it without mapping a staging texture or copying pixels through CPU memory.
- Places the composition visual below Arbor's existing 76-pixel native toolbar.
- Resizes the composition swap chain when the accelerated frame dimensions change.
- Retains the Phase 2 staging/DIB path as a diagnostic fallback when a frame cannot be presented through the composition path.
- Disables accelerated shared-texture mode when D3D11 or DirectComposition initialization fails, preserving CEF software-paint fallback.

## Boundaries

This phase does not yet implement separate browser-UI and web-content surfaces, transparent overlays, multiple CEF browser surfaces, device-loss recovery, or a complete GPU compositor. The current native toolbar remains outside the composition visual.

## Validation

1. CI must compile and link the DirectComposition integration against the pinned Windows SDK and CEF SDK.
2. Run the artifact on Windows and confirm that page content appears below the toolbar.
3. Resize repeatedly and verify that the swap chain tracks the CEF frame dimensions without stale frames.
4. Verify navigation, scrolling, mouse input, and keyboard input.
5. Compare flicker and CPU usage with the Phase 2 build.
6. Confirm fallback behavior when DirectComposition initialization is unavailable.

A successful CI build proves compilation only. It does not prove runtime composition, frame pacing, or flicker elimination.
