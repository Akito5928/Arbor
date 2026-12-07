# Arbor UI API 1.0 (initial contract)

All requests are JSON objects:

```json
{
  "type": "tabs.create",
  "requestId": "request-unique-id",
  "payload": { "windowId": 1, "url": "https://example.com" }
}
```

Successful response:

```json
{ "requestId": "request-unique-id", "ok": true, "data": { "tabId": 2 } }
```

Failure response:

```json
{
  "requestId": "request-unique-id",
  "ok": false,
  "error": { "code": "PERMISSION_DENIED", "message": "Missing UI Pack permission: tabs.create" }
}
```

## Implemented dispatcher methods

- `tabs.list` — `tabs.read`
- `tabs.create` — `tabs.create`
- `tabs.activate` — `tabs.read`
- `tabs.close` — `tabs.close`
- `tabs.reorder` — `tabs.reorder`
- `window.current` — current window ID and browsing mode
- `navigation.go`, `navigation.back`, `navigation.forward`, `navigation.reload` — `navigation.control`
- `history.recent` — `history.read`; rejected in private mode
- `history.clear` — `history.clear`; rejected in private mode
- `bookmarks.list` — `bookmarks.read`
- `bookmarks.add`, `bookmarks.remove` — `bookmarks.write`
- `permissions.get` — `permissions.read`
- `permissions.set` — `permissions.manage`; private decisions are session-memory-only
- `downloads.list` — `downloads.read`
- `downloads.cancel` — `downloads.control`
- `settings.get` — `settings.read`
- `settings.set` — `settings.write`; rejected in private mode
- `app.menu` — built-in menu descriptor

## Security rules

The dispatcher rejects requests unless the caller is marked as a trusted top-level UI frame with exact origin `arbor-ui://app`. It checks each operation against the installed UI Pack's explicitly granted permissions. A pack may be enabled with only a subset of its requested permissions; ungranted operations fail closed.

The CEF message-router bridge is present in source. It injects `window.arbor` only into the trusted top-level `arbor-ui://app/` frame. The browser-side query handler independently verifies the top-level frame and exact internal origin. `cefQuery` may exist in untrusted frames, but those requests are rejected and no `window.arbor` object is injected there. The currently shipped desktop shell does not yet instantiate a separate UI browser surface, so this bridge is not yet the completed UI Pack runtime. The CEF source has not yet been compiled against the pinned Windows SDK.
