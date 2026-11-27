# Slice 08 — Web settings page and REST API (M7)

**Feature short name:** `web-settings` · **Depends on:** 06, 07 (05 for the buzzer test endpoint)
**Goal:** a single embedded web page, reachable on the LAN and over the hotspot, to see status and change intervals, time zone, sound, quiet hours and Wi-Fi, backed by the REST API in `handover/03-technical-spec.md §4.5`.
**Requirements:** FR-4…FR-8 (web), FR-17 (web), FR-26, FR-27, FR-28, FR-31/FR-34 (web), Q1 default; AC-10, AC-12, AC-21, AC-24, AC-25, AC-33 (web), AC-35 (web).

## `/speckit-specify` prompt

```text
Feature: the device's own settings web page.

Why: editing four intervals with − / + buttons on a wall-mounted screen is slow; from a phone or laptop on the office network it is easy. The same page must also work over the device hotspot with no internet (handover/07-open-questions.md Q1: LAN control, no cloud).

Stories:
- P1 — I open http://<device-ip>/ on the office network (or http://192.168.4.1/ on the hotspot) and see one Turkish, phone-friendly page with no external resources (FR-26, AC-24).
- P1 — Section "Demleme süreleri": four minute fields with the current values; Save validates (strictly increasing, in range) and shows a clear error without saving anything partial; "Varsayılanlara dön" restores 25/40/120/180. Changes show on the device within 1 s, also during a running brew (FR-4…FR-7, AC-10, AC-12).
- P1 — Section "Saat dilimi": choose Istanbul, London, Berlin or UTC, or type a POSIX TZ string; the device clock updates immediately (FR-17, AC-21).
- P1 — Section "Ses": sound on/off, quiet hours from/to (or off), and a "Test" button that beeps the buzzer (FR-31, FR-34, AC-33, AC-35).
- P1 — Section "Wi-Fi": current status, network name, signal; change network (scan list + manual), forget network (FR-27).
- P2 — Section "Cihaz": firmware version, IP, uptime, clock sync status, current brew state and elapsed time (FR-27).
- P1 — Every endpoint behaves as documented and bad input (malformed JSON, oversized body, wrong types) returns a 400 error without crashing the device (AC-25).

Rules: no login in v1 (FR-28, Q5). The page is a single file under 20 KB. API contract: handover/03-technical-spec.md §4.5.
```

## `/speckit-plan` prompt

```text
Implementation plan for web-settings:

- Extend components/web/ from slice 06 (do not create a second server). Endpoints exactly as handover/03-technical-spec.md §4.5: GET /, GET /api/status, GET/POST /api/config, POST /api/config/reset, POST /api/buzzer/test, GET /api/wifi/scan, POST /api/wifi, POST /api/wifi/forget. Write contracts/openapi.yaml (or contracts/api.md with JSON examples) in the plan and keep handlers to it.
- /api/config: thresholds in minutes, all-or-nothing (validated with brew_thresholds_valid via settings_set_thresholds); tz partial allowed (validate length ≤ 64 and basic POSIX TZ shape); sound bool; quiet null or {"from":"HH:MM","to":"HH:MM"}. Error body {"error":"<Turkish message>"} with HTTP 400. Body limit 1 KB, reject other Content-Types, cJSON with full type checks.
- /api/status: fw from esp_app_get_description, wifi from wifi_mgr_get_status, time_synced/now (ISO 8601 with offset) from time_sync, brew {running, elapsed_s, state via brew_state_name}.
- HTTP handlers run in the httpd task: they call settings/wifi_mgr/buzzer APIs only (thread-safe, no LVGL); settings events drive the UI refresh as before.
- www/index.html replaces provision.html (keep the captive redirects pointing to /). Vanilla JS fetch(), Turkish labels, mobile-first CSS, < 20 KB (optionally gzip and serve with Content-Encoding: gzip). Embed with EMBED_FILES. A CMake check that fails the build if the file exceeds 20 KB.
- Testing: a host-side script tests/api/smoke.(ps1|py) that hits every endpoint against a device IP with valid, invalid and malformed payloads (AC-25); device quickstart for AC-10, AC-12, AC-21, AC-24 (LAN and AP, airplane-mode phone on AP), AC-33, AC-35.
```

## Notes for tasks / implement
- Run `/speckit-checklist` focused on API contract and input validation.
- Keep Turkish error messages in one table (shared idea with `ui_strings.c`, but the web side is its own file).

## Done when
- API smoke script passes; AC-10, AC-12, AC-21, AC-24, AC-25, AC-33, AC-35 pass.
