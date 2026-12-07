# CEF Rendering Spike - Blocking Technical Decision

Arbor's defining requirement is full UI replacement, including flexible placement of browser content, overlays, menus and custom interaction surfaces. A child-HWND browser is simpler but has airspace/composition limitations. Windowless rendering (OSR) offers control over composition but requires careful implementation of paint scheduling, input, focus, IME, accessibility, DPI, popup widgets, drag/drop and GPU acceleration.

## Candidate direction

Evaluate CEF OSR with accelerated paint and a D3D11 composition path first. Do not declare it production-ready until validated against the exact pinned CEF binary distribution.

## Required proof

- Render a live page and HTML UI surface in one top-level window.
- Resize and move content without tearing or stale frames.
- Verify 100%, 125%, 150% and 200% DPI behavior.
- Verify keyboard focus, mouse capture, wheel, touchpad gestures and IME text input.
- Verify popup widgets, context menus, file dialogs, downloads and DevTools behavior.
- Verify GPU acceleration and software fallback.
- Verify multiple tabs and windows do not block the UI thread.
- Verify CEF sandbox and subprocess startup in a portable folder layout.

## Decision gate

Compare OSR against a child-HWND baseline using the same CEF version. Choose the least complex architecture that meets full UI Pack composition requirements. Keep the CEF version and toolchain pinned only after the sample builds and passes this spike.
