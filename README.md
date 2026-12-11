# Arbor 1.0.0

Arbor is a Windows x64 browser built around complete browser-UI replacement through UI Packs. Its product invariants are:

- Flat tabs; no Tree Tab or parent/child tab hierarchy.
- Core owns browser state, persistence and security policy.
- UI Packs define the browser chrome and interaction model through the versioned Arbor UI API.
- Web content never receives privileged UI API access.
- Vanilla UI is embedded in the Arbor client module as a recovery UI.
- Private sessions are isolated from normal profiles and destroyed after their final window closes.
- Portable Mode is the default. No installer, registry registration or system-wide package installation is required.

## Current source status

This is an actively implemented source tree, not yet a release-certified 1.0.0 binary. The dependency-free host test suite currently verifies the Core and package-validation paths.

Implemented in the source tree:

- C++20 / CMake build foundation and Windows desktop entry point.
- Project-local dependency fetching for SQLite and zlib on Windows.
- SQLite schema, migration checks, profile/window/tab persistence and crash-session restoration.
- Browser state services, navigation history state, history, bookmarks, downloads and site permission storage.
- In-memory private-session download/permission metadata and final-window cleanup hooks.
- Private-session lifecycle and independent CEF request-context keys.
- JSON parser/serializer and a permission-checked UI API dispatcher.
- `.arborpack` ZIP reader with path traversal checks, size limits, CRC verification, compatibility validation and explicit permission grants.
- Embedded Vanilla UI resources and an `arbor-ui://app` CEF resource handler with restrictive response CSP.
- CEF OSR startup/client integration source, `arbor-ui://app` resource handler, and top-level-origin-restricted CEF message-router bridge exposing `window.arbor` only to the internal UI frame.

Not yet release-complete / requires Windows + pinned CEF SDK verification:

- The current CEF host is a single-browser OSR proof path. Browser state supports multiple windows/tabs in Core, but CEF still does not create and manage a separate live browser per tab/window.
- D3D11 accelerated composition and transparent UI/content surface composition.
- Full UI Pack runtime switching, a dedicated UI browser surface, and complete event delivery for all Core state changes.
- CEF navigation, download, permission, popup, DevTools, IME and accessibility handler integration.
- Per-profile and per-private-session CEF RequestContext lifecycle across all tabs/windows.
- End-to-end Windows 10/11 validation, security review, packaging and clean-folder portability test.

Do not mark these items complete until they have been built and tested on Windows with the exact CEF distribution.

## Build environment

- Windows 10/11 x64.
- Visual Studio 2026 with C++ desktop development workload (CEF compiler/toolset compatibility still needs a real build check).
- CMake 4.2+ for the Visual Studio 2026 generator (CMake 3.25+ for host tests).
- PowerShell 7 or Windows PowerShell and the built-in `curl.exe` / `tar.exe` tools.

The pinned CEF Standard Binary Distribution is downloaded into `third_party/cef`; SQLite and zlib are fetched into `out/build/.../_deps`. Nothing is installed globally.

## Get CEF and build

Run from the repository root:

```powershell
.\tools\setup-cef.ps1
.\tools\build-windows.ps1
```

CEF is a large download (approximately 350 MB). The script extracts it only into this repository and removes the archive after successful extraction by default. No installer is run.

The CEF-enabled Release build produces `Arbor.exe` (the official CEF sandbox bootstrap) and `Arbor.dll` (the Arbor client), together with the CEF runtime files. They must remain together in the portable output folder. Arbor does not embed CEF installer configuration, so the bootstrap uses only the adjacent bundled CEF payload.

## Run host tests

On a host with CMake, Ninja, SQLite and zlib:

```sh
cmake --preset host-tests
cmake --build --preset host-tests
ctest --preset host-tests
```

## Portable data

Portable data is stored next to the executable in `data/`; UI Packs are stored in `ui_packs/`; logs are stored in `logs/`. The project does not write browser configuration to the Windows registry. Deleting the Arbor folder removes the portable installation and its local data, so users should back up `data/` first if they want to retain profiles.

## Design documents

- `docs/ARCHITECTURE.md`
- `docs/PORTABLE_POLICY.md`
- `docs/RENDERING_SPIKE.md`
- `docs/UI_API.md`
- `docs/CEF_INTEGRATION.md`
- `docs/IMPLEMENTATION_STATUS.md`
