# Phase 6 — UI / Web Content Separation

## Goal

Turn the current single-browser proof path into two independently owned CEF surfaces:

- **UI Surface** — the selected UI Pack (or embedded Vanilla UI), loaded only from `arbor-ui://app`. It owns browser chrome and is the only surface allowed to receive the privileged `window.arbor` bridge.
- **Web Content Surface** — the active page, loaded from ordinary web origins. It never receives the privileged UI API.

Core remains the source of truth for windows, tabs, navigation, permissions and UI Pack selection. The CEF adapter owns CEF objects and translates lifecycle/input/render callbacks without leaking CEF types into Core.

## Phase boundary

Phase 6 establishes the two-surface architecture and proves one active web-content surface composed with one UI surface in a native window.

Explicitly deferred to the following multi-tab/window phase:

- A separate live CEF browser for every background tab.
- Multiple native windows with independent CEF browser lifecycles.
- Full background-tab suspension/throttling and session restore integration.

This boundary avoids disguising a single active content browser as complete multi-tab support.

## Product and security invariants

1. Only the top-level `arbor-ui://app` UI frame receives `window.arbor`.
2. Web pages, subframes, popups and renderer processes for web content never receive privileged UI API capabilities.
3. UI Pack code has no direct CEF or native API access; it uses the versioned asynchronous UI API.
4. Vanilla UI remains embedded and available as the recovery UI.
5. Core owns authoritative browser state and policy. CEF callbacks are inputs to Core, not an alternate state store.
6. UI and content have independent navigation, focus, input routing, resize and lifecycle.
7. The compositor must support transparent UI chrome/overlays above the web surface, with deterministic z-order and clipping.
8. Private-session isolation and the existing portable deployment policy remain unchanged.

## Implementation milestones

### 6.1 — Surface contracts and ownership

- Introduce platform-neutral identifiers and geometry/state contracts for UI and content surfaces.
- Define the active content viewport, UI overlay bounds, visibility, focus and input-target rules.
- Keep all public Core interfaces free of CEF headers.
- Add host tests for geometry, ownership transitions and input-target selection.

### 6.2 — Multi-layer composition

- [x] Replace the current single DirectComposition visual with an explicit root/content/UI visual tree.
- [x] Place the content visual below the UI visual with deterministic sibling order.
- [x] Configure the composition swap chain for premultiplied alpha and clip the content visual to its viewport.
- [x] Update the content clip when the swap-chain dimensions change; preserve the toolbar offset.
- [x] Keep the existing software paint path as a diagnostic fallback when composition is unavailable.
- [x] Add platform-neutral composition-plan validation and host tests for layer order, alpha policy, identity and clipping.

The UI visual is currently an empty composition layer. Its independent CEF browser and swap chain are intentionally added in 6.3; this milestone establishes the compositor tree and alpha-capable presentation contract, not a completed visible UI overlay.

### 6.3 — Dedicated UI browser

- Create a CEF browser dedicated to `arbor-ui://app/`.
- Load the selected UI Pack entry point, falling back to embedded Vanilla UI.
- Bind the UI API bridge only to the trusted top-level internal UI frame.
- Route Core state-change events to the UI surface through a documented event contract.
- Implement safe UI Pack activation/reload and recovery to Vanilla UI without granting the pack native/CEF access.

### 6.4 — Dedicated active web-content browser

- [x] Keep the active page in its own windowless CEF browser and client, separate from the UI browser.
- [x] Add a platform-neutral active-content binding associating a Core TabId with a CEF BrowserId and a monotonically increasing generation.
- [x] Reject stale lifecycle/event notifications unless tab, browser and generation all match the current binding.
- [x] Validate content-address events and explicitly reject the privileged internal UI origin.
- [x] Add host tests for binding replacement, stale callbacks, mismatched identities and address validation.
- [ ] Route CEF address/title/loading callbacks through the host window thread into BrowserService; verify actual navigation state synchronization in the Windows app.
- [x] Keep UI and content browser identifiers and lifecycle independent.

The CEF content browser is already a distinct browser instance. This milestone adds the Core-facing identity and stale-event contract; the callback-to-BrowserService adapter and live Windows navigation verification remain follow-up work before 6.4 is fully accepted.

### 6.5 — Input, focus and viewport routing

- Route pointer, wheel, keyboard, IME/focus and accessibility entry points to the correct surface.
- UI chrome receives input in its hit regions; page input is delivered only inside the active content viewport.
- Handle resize, DPI transitions, popups and focus changes without stale geometry.
- Define and test behavior when the UI surface is unavailable; recovery must remain possible through Vanilla UI.

### 6.6 — Windows integration and verification

- Build against the pinned CEF SDK on Windows 10/11 x64.
- Verify transparent overlay composition, hit testing, navigation separation and privileged-bridge isolation.
- Verify normal and private session context selection for the content browser.
- Update `docs/IMPLEMENTATION_STATUS.md` only for behavior actually built and tested.
- Keep multi-tab/multi-window CEF lifecycle explicitly unverified until the next phase.

## Acceptance criteria

Phase 6 is complete only when:

- The UI and web page are rendered by different CEF browser instances.
- The UI surface remains interactive while the content surface navigates independently.
- The UI surface can be switched/recovered between an installed UI Pack and embedded Vanilla UI.
- The web content surface cannot access `window.arbor` or dispatch accepted privileged UI API calls.
- Transparent UI overlays, content clipping, resize and per-monitor DPI behavior work on Windows.
- Pointer and keyboard input are delivered to the intended surface.
- Host tests and the pinned-CEF Windows build pass, with manual Windows verification recorded.
- Documentation clearly distinguishes Phase 6's two-surface proof from the later full multi-tab/multi-window lifecycle.

## Non-goals

- Tree Tab or parent/child tab hierarchy.
- Extensions or arbitrary third-party native plugins.
- Replacing CEF or changing the pinned CEF version as a shortcut.
- Installing dependencies globally or adding an installer.
- Removing CEF runtime files based only on package size.
