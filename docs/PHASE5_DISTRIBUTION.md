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

The previous archive size is not directly comparable to extracted size. CI reports the portable extracted size after excluding development/test outputs, and GitHub Actions reports the compressed artifact size separately.

### Final Phase 5 CI measurement

Run [#29](https://github.com/Akito5928/Arbor/actions/runs/48718366537), commit `5570a3a39eeae2163ef6ffd2915123f0400beb3b`:

| Metric | Previous baseline | Phase 5 result |
|---|---:|---:|
| Compressed Actions artifact | 195,357,593 bytes | 192,884,888 bytes |
| Extracted runtime | 417.86 MiB | 411.07 MiB |
| Runtime file count | 241 | 235 |
| Release build duration | Not recorded | 123.08 seconds |
| Automated tests | — | 2 passed, 0 failed |

The compressed artifact is 2,472,705 bytes smaller (about 1.27%). The extracted runtime is about 6.79 MiB smaller. CI pruning removed six build-only files totaling 6.80 MiB. No CEF runtime payloads or locale packs were removed.

Artifact SHA-256: `552d3b6b6325704a366ab14163a46e99f330b8747c8984111b620280ee902bce`.
The Actions artifact is retained for 14 days from the run date.

## Startup measurement

The CI build duration is measured independently from application startup. Startup instrumentation now writes elapsed milliseconds to the Arbor log at these milestones: portable directories ready, core ready, CEF initialized, and first CEF paint callback. The first paint callback is a rendering milestone, not a guarantee that the first frame has been visibly presented by the desktop compositor.

A reliable end-to-end startup number still needs to be collected on a real Windows desktop because hosted CI does not provide a reliable interactive desktop session. Use the first visible browser frame as the end point; do not use build duration or process creation time as a substitute. This is documented as a remaining real-device validation item, not claimed as a completed benchmark.

## Runtime safety policy

No CEF runtime assets or locales are removed in Phase 5. Chromium may load language packs and resources based on runtime configuration and host environment. A future locale reduction requires explicit locale selection plus clean-machine tests for Japanese and English UI, navigation, rendering, sandbox subprocess startup and representative web content.

## Portable package policy

The portable ZIP contains only files needed to run Arbor. Developer import libraries, debug symbols, object files and test executables are not shipped. The build tree remains available during CI tests; pruning happens only after tests pass.
