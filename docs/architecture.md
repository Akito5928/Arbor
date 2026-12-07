# Arbor 1.0.0 Architecture Baseline

## Product invariants

1. Arbor is a general-purpose browser with flat tabs. There is no Tree Tab feature.
2. UI Packs can replace the complete browser chrome and interaction model.
3. Core owns browser state, persistence and policy. UI Packs operate through a versioned asynchronous Arbor UI API.
4. Web content never receives privileged UI API capabilities.
5. Vanilla UI is embedded in the Arbor client module and is the recovery surface.
6. Private browsing is a first-class isolated session, not a visual theme.
7. Portable Mode is the default. No installer or registry-based configuration is required.

## Intended layers

- UI Layer: Vanilla UI or selected UI Pack, implemented with HTML/CSS/JS.
- UI API: versioned asynchronous request/event contract; schema, origin and permission checks in Core.
- Core: application, windows, tabs, navigation, profiles, sessions, privacy, history, bookmarks, downloads, permissions and settings.
- CEF Adapter: owns all CEF-specific types and translates callbacks into Core events.
- Platform: Windows process, filesystem, windowing, input and GPU abstractions.
- Storage: SQLite for Arbor-owned metadata; Chromium owns cookies, HTTP cache and Web Storage inside isolated CEF RequestContexts.

Platform is a cross-cutting abstraction used by Core and the CEF Adapter.

## State model

Application -> Windows -> Tabs. Tabs are flat and ordered within a window. A window belongs to a normal profile or a private session. A private session may be shared by multiple private windows, but is isolated from normal profiles and destroyed when its final window closes.

## Dependency direction

Core public headers must not include CEF headers or expose CEF classes. CEF-specific code stays under the adapter boundary. UI Pack code must not call CEF APIs directly. Persistent storage is accessed through storage interfaces.

## CEF rendering composition

The intended product renderer is CEF OSR with a UI surface and content surface composed by Arbor. A software OSR path is present as an initial proof path. D3D11 accelerated composition, transparent overlays, input routing and multiple independent tab surfaces remain release gates. A native child-HWND-only architecture is not accepted as the final design because it cannot guarantee arbitrary UI Pack overlays and composition.
