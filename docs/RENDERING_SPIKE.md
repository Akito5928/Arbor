# CEF Rendering Spike

This spike is governed by [Phase 1 Rendering Design](PHASE1_RENDERING_DESIGN.md).

## Blocking decision

Arbor requires independent browser UI and web-content surfaces that can be composed freely. A child-HWND browser is a useful baseline but its airspace limitations prevent it from being accepted as the final renderer without a demonstrated solution.

The preferred candidate is CEF Windowless Rendering (OSR) with accelerated paint, D3D11 shared-texture composition and DirectComposition. This remains a candidate until the exact pinned CEF SDK and runtime pass the validation gates.

## Required proof

- Render independent UI and web-content surfaces in one top-level window.
- Verify alpha composition and arbitrary UI overlays.
- Resize and move surfaces without tearing, stale frames or flicker.
- Verify 100%, 125%, 150% and 200% DPI behavior.
- Verify keyboard focus, mouse capture, wheel, touchpad gestures and IME.
- Verify popup widgets, context menus, file dialogs, downloads and DevTools.
- Verify GPU acceleration, software fallback and device-loss recovery.
- Verify multiple tabs and windows do not block the UI thread.
- Verify CEF sandbox and subprocess startup in a portable folder layout.
- Measure frame pacing and CPU/GPU utilization during long-running tests.

## Decision rule

Do not select a renderer solely because it compiles. Choose the least complex supported architecture that passes composition, input, DPI, lifecycle and stability tests.

If the accelerated shared-texture path is unavailable or unstable in the pinned CEF build, record the limitation and evaluate alternatives before integrating a renderer into the product.

The existing software OnPaint + DIB implementation is a diagnostic baseline only. Its presence is not evidence that the flicker issue is resolved.
