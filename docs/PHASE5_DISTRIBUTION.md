# Phase 5 — Distribution, startup, and application identity

## Goals
- Reduce the size and time cost of the portable Windows distribution without removing required CEF runtime assets.
- Establish the repository's root `icon.svg` as the single canonical application icon.
- Measure packaging and startup before making performance claims.

## Application icon
- `icon.svg` remains the editable source of truth.
- `tools/generate-icon.py` rasterizes its polygon paths and linear gradients into a multi-resolution Windows icon (16, 24, 32, 48, 64, 128, and 256 px) using Pillow only; no Cairo/GTK runtime is required.
- The generated `resources/arbor.ico` is embedded in ArborClient.dll as a native icon resource.
- The window class loads large and small icons from the client module.
- The CEF bootstrap executable is copied to `Arbor.exe`; the CI build uses pinned rcedit v2.0.0 to set the same icon on that executable. Local builds may set `ARBOR_RCEDIT_EXECUTABLE` to a local rcedit path.

## Distribution analysis
The previous Actions artifact was 195,635,056 bytes (about 186.6 MiB). This is the uploaded artifact archive size, not the extracted runtime directory size. The current CEF copy lists are intentionally retained until a file-by-file runtime dependency audit proves an item can be removed.

## Build measurements
CI records the extracted Release directory size and file count after staging, including the largest 30 files. It also records build duration. Startup timing requires repeatable on-device measurement and is not inferred from build duration.

## Safety policy
Never remove CEF binaries, locales, resources, or data files solely because they appear large. Any future reduction must be validated with clean startup, navigation, rendering, sandbox subprocesses, and representative web content.
