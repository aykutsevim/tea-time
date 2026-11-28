# Implementation Plan: Wi-Fi Provisioning & Main-Screen Status (Slice 06)

**Branch**: `007-wifi-provisioning` | **Date**: 2026-11-28 | **Spec**: [spec.md](file:///D:/work_iot/tea-time/specs/007-wifi-provisioning/spec.md)

**Input**: Feature specification from `specs/007-wifi-provisioning/spec.md` and plan prompt from `docs/slices/06-wifi-provisioning.md`.

## Summary

Deliver SoftAP captive-portal Wi-Fi provisioning, automatic STA reconnection with exponential backoff and 2-minute APSTA fallback, a minimal self-contained Turkish provisioning web server (`components/web`), and main-screen Wi-Fi status/banner/toast/forget-dialog UI (`components/ui/ui_wifi.c`) — running entirely non-blockingly on Core 0 while LVGL and the brew timer run undisturbed on Core 1.

## Technical Context

**Language/Version**: C11 (`-Wall -Wextra -Werror`) on ESP-IDF 5.4.x (`esp32s3`); vanilla HTML5/CSS/JS embedded in flash rodata for the offline captive-portal setup page.

**Primary Dependencies**: ESP-IDF 5.4.x built-in `esp_wifi`, `esp_netif`, `esp_event`, `esp_http_server`, `lwip`, `json` (`cJSON`), `mbedtls` (SHA-256 for MAC-derived AP password); unmodified `lvgl/lvgl` `~8.4.0` from ESP Component Registry (enabling built-in `CONFIG_LV_USE_QRCODE=y` for optional Q3 QR code).

**Storage**: Wi-Fi credentials stored exclusively by the ESP-IDF Wi-Fi driver (`WIFI_STORAGE_FLASH`, `nvs.net80211` namespace) — never in `"teatimer"`. Runtime storage mode kept at `WIFI_STORAGE_RAM` except during explicit credential save (on test success) or explicit forget, guaranteeing 0 NVS writes during boot, AP startup, scanning, retries, and failed tests (`NFR-3`, `AC-29`).

**Testing**: Host unit tests for `components/brew_model` (`ctest`, 42 existing tests must remain green); on-device hardware verification of `AC-13`–`AC-19`, `AC-8`, `AC-28`, `AC-29` on Waveshare ESP32-S3-Touch-LCD-4.3 with real Android & iOS phones, router outage/recovery, UI stall-gap logging, and a 30-minute traffic soak.

**Target Platform**: Waveshare ESP32-S3-Touch-LCD-4.3 (`ESP32-S3-WROOM-1-N16R8`, 16 MB flash, 8 MB octal PSRAM, ST7262 800×480 RGB565 panel, GT911 capacitive touch).

**Project Type**: Embedded firmware (ESP-IDF multi-component project).

**Performance Goals**: Boot to first frame `< 2 s` (`NFR-2`, `AC-28`); zero UI/timer stalls `> 100 ms` during scanning, connecting, failing, or HTTP serving (`FR-25`, `NFR-1`, `AC-18`); zero visible RGB display drift or flicker over 30 minutes of continuous Wi-Fi traffic (`AC-19`).

**Constraints**: Wi-Fi + LwIP + HTTP + DNS on Core 0, LVGL on Core 1; zero `lv_*` calls outside `components/ui` / LVGL task; 1 KB max HTTP request body; offline-only HTML (< 20 KB, no external CDN); no web auth in v1 (`Q5`); Turkish UI strings centralized in `components/ui/ui_strings.c`.

**Scale/Scope**: 2 new ESP-IDF components (`components/net`, `components/web`), 1 new UI module (`components/ui/ui_wifi.c/.h`), updates to `ui_main.c`, `ui_strings.c/.h`, `ui_theme.c/.h`, `main/main.c`, `sdkconfig.defaults`. HTTP API shapes match `docs/design/technical-spec.md §4.5` so Slice 08 extends rather than replaces them.

## Constitution Check

*GATE: Evaluated before Phase 0 and re-checked post-Phase 1 design.*

| Principle | Gate Requirement | Status | Verification |
|---|---|---|---|
| **I. Spec-Traceable Delivery** | Every artifact traces to `FR-19`–`FR-25`, `FR-26`, `FR-28`, `NFR-1`–`NFR-3`, `AC-8`, `AC-13`–`AC-19`, `AC-28`, `AC-29`, `Q2`, `Q3`, `Q5`, `D3`; ends in buildable, flashable state checked on device. | **PASS** | Spec, contracts, and quickstart explicitly map every ID. |
| **II. Pure, Tested Core Logic** | `components/brew_model` stays pure C11 with no IDF/LVGL includes; host tests pass. | **PASS** | `brew_model` is not modified; all 42 host tests remain green. |
| **III. UI Thread Safety** | No `lv_*` calls in `components/net` or `components/web`; `NET_EVENT` handler only sets atomic flags drained by the 250 ms `lv_timer`; widgets updated only on change; no blocking on Wi-Fi/HTTP. | **PASS** | `wifi_mgr` exposes mutex-copied snapshots; `ui_wifi` runs strictly on the LVGL task; all Wi-Fi/DNS/HTTP tasks run on Core 0. |
| **IV. Unmodified Dependencies & Board Code** | LVGL 8.4.0 unmodified from registry (`LV_USE_QRCODE=y` is stock Kconfig); `components/board` untouched. | **PASS** | Zero changes to `components/board/` or `managed_components/`. |
| **V. Resource Discipline** | NVS writes ONLY on explicit save (after STA success) or forget, logged; large Wi-Fi/LwIP buffers in PSRAM (`SPIRAM_TRY_ALLOCATE_WIFI_LWIP=y`); HTML in flash rodata; boot `< 2 s`. | **PASS** | `WIFI_STORAGE_RAM` default after boot load; `wifi_mgr_start()` and `web_server_start()` execute after `ui_main_create()`. |
| **VI. Code Quality Gates** | C11 `-Wall -Wextra -Werror` on `net`, `web`, `ui`, `main`; `PRIu32`/`PRId64`; one `static const char *TAG` per logging `.c`; file-static widgets; Turkish strings in `ui_strings.c`. | **PASS** | Enforced in every `CMakeLists.txt` and code review. |
| **VII. Simplicity** | LAN/hotspot-only, no cloud, no v1 auth (`Q5`), minimal Wi-Fi setup page only (intervals/TZ/full settings deferred to Slice 07–08). | **PASS** | Scope strictly bounded to Slice 06. |

**Post-Phase 1 Re-check**: All 7 principles remain **PASS** with zero violations. No Complexity Tracking entries required.

## Project Structure

### Documentation (this feature)

```text
specs/007-wifi-provisioning/
├── plan.md                      # This file (/speckit-plan output)
├── research.md                  # Phase 0 design decisions & ESP-IDF research
├── data-model.md                # Phase 1 state machine, entities, and JSON schemas
├── quickstart.md                # Phase 1 on-device verification guide (AC-13..AC-19)
├── contracts/
│   └── net-web-api.md           # C headers (wifi_mgr, captive_dns, web_server, ui_wifi) & HTTP API
├── checklists/
│   └── requirements.md          # Spec quality validation checklist (16/16 pass)
└── tasks.md                     # Phase 2 output (/speckit-tasks — not created here)
```

### Source Code (repository root)

```text
sdkconfig.defaults               # Add SoftAP, PSRAM Wi-Fi/LwIP, Core-0 pinning, HTTPD, LWIP sockets, LV_USE_QRCODE
main/
├── CMakeLists.txt               # Add REQUIRES net web
└── main.c                       # Call wifi_mgr_start() and web_server_start() after ui_main_create()

components/
├── net/                         # NEW: Wi-Fi state machine & captive DNS (no LVGL)
│   ├── CMakeLists.txt           # C11 -Wall -Wextra -Werror
│   ├── README.md                # Component overview & state machine summary
│   ├── include/
│   │   ├── wifi_mgr.h           # Public API, NET_EVENT base, wifi_mgr_status_t, scan types
│   │   └── captive_dns.h        # Internal/component DNS responder start/stop API
│   ├── wifi_mgr.c               # STA/AP/APSTA state machine, MAC-derived WPA2 pw, backoff, scan cache
│   └── captive_dns.c            # UDP/53 responder (Core 0 task) answering A queries with 192.168.4.1
├── web/                         # NEW: minimal HTTP server & embedded provisioning page (no LVGL)
│   ├── CMakeLists.txt           # C11 -Wall -Wextra -Werror, EMBED_TXTFILES "www/provision.html"
│   ├── README.md                # Endpoints & extensibility notes for Slice 08
│   ├── include/
│   │   └── web_server.h         # web_server_start() / web_server_stop()
│   ├── web_server.c             # esp_http_server, captive 302 redirects, /api/status, /api/wifi/*
│   └── www/
│       └── provision.html       # Self-contained Turkish mobile-first Wi-Fi setup page (vanilla JS, < 10 KB)
└── ui/
    ├── CMakeLists.txt           # Add ui_wifi.c, REQUIRES net
    ├── README.md                # Document Wi-Fi header icon, banner, toast, and forget dialog
    ├── ui_wifi.h                # Internal UI Wi-Fi presenter API
    ├── ui_wifi.c                # Header icon/badge/blink anim, 3 s hold timer, banner+QR, tap toast, forget dialog
    ├── ui_main.c                # Wire NET_EVENT atomic flags, Wi-Fi button callbacks, perf max-gap metric
    ├── ui_strings.h / .c        # Turkish Wi-Fi banner, toast, and forget dialog strings
    └── ui_theme.h / .c          # Shared styles for Wi-Fi toast pill & danger confirm button
```

**Structure Decision**: Follows the exact component layout prescribed in `docs/design/technical-spec.md §3` (`components/net`, `components/web`, `components/ui`), keeping `net` and `web` completely decoupled from LVGL and isolating all Wi-Fi UI widgets inside `components/ui/ui_wifi.c` to keep `ui_main.c` small and maintainable.

## Complexity Tracking

No Constitution violations — table intentionally empty.
