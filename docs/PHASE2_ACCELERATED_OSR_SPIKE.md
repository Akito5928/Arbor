# Phase 2 — Accelerated OSR Shared-Texture Proof

**Status:** implementation spike; final GPU presentation is not yet complete.

## What this phase enables

- Enables CEF shared-texture OSR for the single current browser when a hardware D3D11 device and its D3D11.1 interface can be created.
- Receives `OnAcceleratedPaint` and opens the callback-scoped shared handle with `ID3D11Device1::OpenSharedResource1`.
- Copies the callback resource into an Arbor-owned D3D11 texture before the callback returns. CEF documents that the source handle is pool-managed, may differ from frame to frame, has no keyed mutex, and must not be retained or accessed after callback return.
- Uses a staging texture for diagnostic CPU readback into the existing Win32 DIB presentation path. This deliberately keeps the visible path inspectable while proving handle access and copy ownership.
- Falls back to the existing software `OnPaint` path if D3D11 initialization fails before browser creation.

## Important limitation

This is not the final compositor and does not claim to eliminate all flicker. The readback path is diagnostic and introduces a GPU-to-CPU transfer. DirectComposition / GPU swap-chain presentation, independent UI and content surfaces, alpha composition, and device-loss recovery remain later work.

## Validation

1. Confirm CI builds against the pinned CEF SDK and links D3D11/DXGI.
2. Launch the portable build on Windows with a hardware-accelerated D3D11 adapter.
3. Verify the page paints through `OnAcceleratedPaint` and resizes without stale dimensions.
4. Exercise software fallback on a machine where D3D11 device creation is unavailable, if practical.
5. Compare frame pacing and CPU/GPU usage; do not treat CI compilation as runtime GPU proof.

## Resource rules

The shared CEF handle is opened and copied synchronously inside the callback. It is never stored. The owned texture and staging texture are Arbor resources and remain under the D3D11 context's serialized access on the CEF UI callback thread.
