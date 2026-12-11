# Implementation Status — Arbor 1.0.0

## Verified in the current development environment

- CMake host-tests configure and build.
- SQLite schema initialization and service CRUD.
- Normal profile/window/tab persistence and session restoration state.
- Navigation state, history, bookmarks, downloads and site permission storage.
- Private session sharing and final-window destruction.
- Private download metadata and site permission decisions are memory-only and cleared by the session-close hook.
- UI API JSON parsing, trusted-frame rejection, permission checks and private-mode history rejection.
- `.arborpack` ZIP extraction for stored/deflate entries, CRC verification, bounded extraction, path validation, manifest compatibility and explicit permission grants.
- CEF source integration for the `arbor-ui://app` resource handler, strict CSP and a CEF message-router bridge that validates trusted top-level internal UI frames before dispatching UI API requests.

## Not verified here

- Windows build of ArborClient and CEF wrapper.
- CEF bootstrap execution and sandbox enforcement on Windows.
- CEF browser startup, web rendering, OSR input and DIB presentation.
- D3D11 accelerated composition and transparent overlay composition.
- Multi-tab/multi-window CEF browser lifecycle.
- CEF Windows build and runtime behavior of the UI API bridge.
- Full UI Pack runtime switching, a dedicated UI browser surface, and complete event delivery for all Core state changes.
- Downloads, permissions, popups, DevTools, printing, PDF, IME and accessibility end-to-end.
- Windows clean-folder portability and release packaging.

## Release rule

Arbor is not 1.0.0 complete until all items above are implemented, tested on Windows 10/11 x64, and the release checklist passes. Passing host tests is necessary but not sufficient.
