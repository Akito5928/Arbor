# Phase 5 — Distribution, startup, and application identity

## Completed work

- The root `icon.svg` is the canonical editable icon source.
- CI generates a multi-resolution ICO using Pillow only and embeds it in `Arbor.dll`.
- CI applies the same icon to the CEF `bootstrap.exe` staged as `Arbor.exe`.
- The icon renderer follows SVG's default `objectBoundingBox` linear-gradient coordinate system.
- CI measures Release build duration and the extracted portable runtime size/file count.
- Tests run before packaging. Packaging removes only build outputs (`.lib`, `.exp`, `.pdb`, `.ilk`, `.obj`) and Arbor's two test executables.
- All CEF DLLs, resource packs, locale packs, subprocess assets and runtime files are retained unchanged.

## Baseline and runtime footprint

The previous uploaded artifact archive was 195,635,056 bytes (about 186.5 MiB). The corresponding extracted runtime was 417.86 MiB across 241 files. The largest file was `libcef.dll` at 294,670,848 bytes; this is the CEF engine and is not a safe trimming target.

The previous archive size is not directly comparable to extracted size. CI now reports the portable extracted size after excluding development/test outputs, and GitHub Actions reports the compressed artifact size separately.

## Startup measurement

The CI build duration is measured independently from application startup. Startup must be measured on a real Windows desktop because hosted CI does not provide a reliable interactive desktop session. Use the first visible browser frame as the end point; do not use build duration or process creation time as a substitute.

## Runtime safety policy

No CEF runtime assets or locales are removed in Phase 5. Chromium may load language packs and resources based on runtime configuration and host environment. A future locale reduction requires explicit locale selection plus clean-machine tests for Japanese and English UI, navigation, rendering, sandbox subprocess startup and representative web content.

## Portable package policy

The portable ZIP contains only files needed to run Arbor. Developer import libraries, debug symbols, object files and test executables are not shipped. The build tree remains available during CI tests; pruning happens only after tests pass.
