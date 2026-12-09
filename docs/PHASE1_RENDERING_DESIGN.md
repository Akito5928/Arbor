# Phase 1 — Rendering and Browser Surface Foundation

**Status:** implementation baseline; renderer selection remains an explicit validation gate.

## Goals

Phase 1 removes the current single-window paint loop as an architectural assumption. It establishes stable ownership boundaries before the multi-tab and UI Pack work begins.

The current software OSR + DIB path is retained only as a diagnostic fallback. It is not the product renderer and must not be treated as a flicker fix.

## Surface model

Arbor owns two independently managed surface roles:

- **Browser UI surface:** renders the trusted `arbor-ui://app` document (Vanilla UI or the selected UI Pack).
- **Web content surface:** renders one web document for the active tab.

The surfaces have independent browser lifetimes, resize notifications, focus state, navigation state and frame delivery. The compositor is responsible for arranging them in the native window. The UI surface may overlay, surround or partially cover the content surface.

A surface's role is immutable after creation. A UI surface must never be repurposed as a content surface, or vice versa.

## Ownership and threading

- The application/Core owns logical surface identities and desired visibility.
- The CEF adapter owns every CEF browser and CEF callback object.
- The rendering backend owns pixel buffers, D3D11 resources, synchronization primitives and swap-chain resources.
- The Windows platform layer owns the top-level HWND, window message routing, DPI notifications and native input capture.
- CEF UI-thread operations are marshalled to the CEF UI thread.
- D3D11 immediate-context operations are serialized on the renderer's designated render thread.
- No CEF object or D3D11 handle is exposed through Core public headers.
- Shutdown order is: stop accepting input, close CEF browsers, wait for close callbacks, release shared textures, release compositor/device resources, then destroy the native window.

## Frame contract

`include/arbor/rendering/RenderTypes.h` defines the platform-neutral metadata contract:

- immutable surface role;
- pixel dimensions, not logical DIP dimensions;
- monotonically increasing frame sequence;
- device scale factor;
- alpha-channel presence;
- damage rectangles expressed in surface pixel coordinates.

Frame metadata is validated before it is submitted to a compositor. A renderer backend retains ownership of actual CPU/GPU frame storage; metadata never transfers ownership of a GPU handle.

## Candidate renderer

The preferred candidate is CEF Windowless Rendering (OSR) with accelerated paint, D3D11 shared-texture composition and DirectComposition presentation.

This is a candidate, not yet a validated implementation. The exact CEF 156 headers and runtime must prove that the required accelerated-paint callbacks, shared-handle lifetime and synchronization behavior are available and stable.

The software `OnPaint` path remains a fallback for diagnostics and systems where accelerated composition is unavailable. It must not be continuously copied into a DIB on every native paint as the primary presentation strategy.

## Validation gates

1. Build a minimal CEF 156 accelerated-OSR spike independently of browser features.
2. Verify the accelerated paint callback and texture-sharing contract against the pinned SDK.
3. Present a single live surface through D3D11 and DirectComposition.
4. Add a second independent surface and verify alpha composition.
5. Test resize, minimize/restore, DPI 100/125/150/200%, multi-monitor movement and device-loss recovery.
6. Test keyboard focus, mouse capture, wheel, IME, popup widgets, context menus, drag/drop and DevTools.
7. Compare CPU/GPU utilization and frame pacing against the current software DIB baseline.
8. Keep the software fallback until the accelerated path passes all gates.

## Decision rule

Do not select a renderer solely because it compiles. The chosen renderer must pass the composition, input, DPI, lifecycle and long-running stability gates. If CEF 156 does not expose a reliable shared-texture path, document the limitation and evaluate the least-complex supported alternative before integrating it into the product.

## Phase 1 exit criteria

- Core-facing rendering contracts contain no CEF or Windows types.
- UI and content surfaces have independent identities and lifetimes in the design.
- CEF and renderer resource ownership and shutdown order are documented.
- A compile-time/runtime test validates the platform-neutral frame contract.
- The accelerated-OSR proof either passes with recorded evidence or remains explicitly blocked; it is never silently marked complete.
