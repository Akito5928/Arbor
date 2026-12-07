# CEF Integration

## Pinned binary

The current candidate is the CEF 156.0.14 Standard Binary Distribution for Windows x64:

`cef_binary_156.0.14+g4fa4ab5+chromium-156.0.8078.48_windows64.tar.bz2`

The official CEF build page lists this as its current stable build at the time this baseline was prepared. The package includes the headers, CMake integration, wrapper sources, runtime binaries and resources needed by a client application.

## Sandbox bootstrap model

The current CEF Windows sandbox path uses the official `bootstrap.exe` and a client DLL exporting `RunWinMain`. Arbor therefore builds `Arbor.dll` and stages the official bootstrap binary as `Arbor.exe`. The bootstrap passes `sandbox_info` to `RunWinMain`; Arbor forwards it to both `CefExecuteProcess` and `CefInitialize`. This is a Release-only configuration because Debug and Release sandbox payloads are not interchangeable.

CEF 151.1+ also contains an optional CEF Installer Library inside the bootstrap. It is activated only when a `CEF_INSTALLER_CONFIG` resource is embedded in the client DLL or bootstrap executable. Arbor deliberately does not embed that resource and does not call the installer API. The bootstrap therefore loads the adjacent, bundled `libcef.dll` and runtime files; no shared installation, registry registration, CDN update or uninstall operation is enabled. This is CEF bootstrap mode, not an Arbor installer.

CEF documents code-signing requirements for production bootstrap deployments: the bootstrap executable, client DLL and `chrome_elf.dll` must satisfy the same-certificate validation rules. Development builds may run under the distribution's unsigned-development allowance, but production signing is a release gate. Do not install a certificate into the user's Windows trust stores automatically.

## Toolchain compatibility gate

The current CEF upstream binary-distribution CMake instructions identify Visual Studio 2022 on Windows. Arbor's IDE target is Visual Studio 2026, but the CEF 156 binary's compatibility with the selected VS2026 MSVC toolset must be proven by building the wrapper and Arbor client. Do not assume that the IDE version and the compiler ABI are interchangeable. If the build fails due to toolset incompatibility, use a compatible MSVC v143 toolset if it is already available; do not silently install a full Visual Studio instance or alter global configuration.

## Runtime staging

The CMake post-build step copies CEF binary files and resources beside `Arbor.exe` and `Arbor.dll`. Keep the exact runtime files from the selected distribution; do not cherry-pick or replace `libcef.dll` independently.

## Rendering gate

The current OSR host uses the software `OnPaint` path and a DIB presentation surface. The internal `arbor-ui://app` scheme serves the active UI Pack or embedded Vanilla UI, and the message-router bridge grants `window.arbor` only to a trusted top-level internal UI frame. The desktop host still starts a content browser directly; a dedicated UI browser surface and content composition have not yet been implemented. This is a functional starting point, not the final performance/composition implementation. D3D11 texture upload or accelerated shared-texture composition, alpha overlays, high-DPI behavior, IME, popup widgets and input routing must pass the rendering spike before release.
