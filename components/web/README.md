# components/web

Embedded HTTP server (`esp_http_server`, Core 0, no LVGL) serving the offline Turkish Wi-Fi setup page and JSON APIs.

## Files

| File | Role |
|---|---|
| `include/web_server.h` | `web_server_start()` / `web_server_stop()` |
| `web_server.c` | Port-80 HTTP server (Core 0), Android/iOS/Windows captive-portal 302 redirects, `GET /`, `GET /api/status`, `GET /api/wifi/scan`, `POST /api/wifi` (1 KB max body, `cJSON`), `POST /api/wifi/forget` |
| `www/provision.html` | Self-contained mobile-first Turkish setup page (vanilla JS, zero external resources, `< 10 KB`) |

## Extensibility for Slice 08

Response shapes match `docs/design/technical-spec.md §4.5` so Slice 08 adds `/api/config`, `/api/config/reset`, `/api/buzzer/test`, and replaces/extends the embedded HTML page without breaking existing Wi-Fi or status clients.
