# Portable First Policy

- Normal distribution is an extracted folder; no installer is required.
- `Arbor.exe`, `Arbor.dll`, CEF runtime files, resources and locales remain together.
- User data is stored under `data/` beside the executable by default.
- UI Packs are stored under `ui_packs/`; logs under `logs/`; temporary files under `data/temporary/`.
- Build outputs and fetched dependencies stay under this repository's `out/` and `third_party/` directories.
- Do not modify PATH, registry settings, system-wide environment variables or global package directories.
- Do not install dependencies globally when a repository-local copy is practical.
- CEF is fetched into `third_party/cef`; SQLite and zlib are fetched into the project-local CMake build directory on Windows.
- CEF's own sandbox bootstrap is used; CEF's optional shared-install/update mechanism is not enabled.
- A portable data directory is user data. Removing the Arbor folder removes that data, so the application must provide backup/export guidance before destructive cleanup.
