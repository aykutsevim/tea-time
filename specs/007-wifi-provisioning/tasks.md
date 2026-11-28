# Tasks: Wi-Fi Provisioning & Main-Screen Status (Slice 06)

**Input**: Design documents from `specs/007-wifi-provisioning/`
**Prerequisites**: `plan.md` (required), `spec.md` (required), `research.md`, `data-model.md`, `contracts/net-web-api.md`, `quickstart.md`

**Tests**: `components/brew_model` is not modified in this slice; its 42 existing host unit tests are verified unchanged in Polish. Hardware acceptance criteria (`AC-13`–`AC-19`, `AC-8`, `AC-28`, `AC-29`) are verified on the real device via `quickstart.md`.

**Organization**: Tasks are grouped by user story (`US1`–`US7`) from `spec.md` so each story is independently verifiable, building the Core-0 networking state machine and HTTP server cleanly before wiring the Core-1 LVGL UI (`docs/slices/06-wifi-provisioning.md` notes).

## Format: `[ID] [P?] [Story] Description`

- **[P]**: Can run in parallel (different files, no dependencies on incomplete tasks)
- **[Story]**: Which user story this task belongs to (`[US1]`–`[US7]`)
- Exact file paths are included in every task description.

---

## Phase 1: Setup (Shared Infrastructure)

**Purpose**: Enable required ESP-IDF Wi-Fi/HTTP/QR Kconfig defaults and create the `components/net` and `components/web` component skeletons and public header contracts.

- [X] T001 Update `sdkconfig.defaults` with `CONFIG_ESP_WIFI_SOFTAP_SUPPORT=y`, `CONFIG_SPIRAM_TRY_ALLOCATE_WIFI_LWIP=y`, `CONFIG_ESP_WIFI_TASK_PINNED_TO_CORE_0=y`, `CONFIG_LWIP_TCPIP_TASK_AFFINITY_CPU0=y`, `CONFIG_HTTPD_MAX_REQ_HDR_LEN=1024`, `CONFIG_LWIP_MAX_SOCKETS=16`, and `CONFIG_LV_USE_QRCODE=y` (`docs/design/technical-spec.md §8`, `research.md R8/R9`)
- [X] T002 [P] Create `components/net/CMakeLists.txt` (C11 `-Wall -Wextra -Werror`, `REQUIRES esp_event esp_netif esp_wifi`, `PRIV_REQUIRES esp_timer lwip mbedtls`) and public headers `components/net/include/wifi_mgr.h` and `components/net/include/captive_dns.h` per `contracts/net-web-api.md §1–§2`
- [X] T003 [P] Create `components/web/CMakeLists.txt` (C11 `-Wall -Wextra -Werror`, `EMBED_TXTFILES "www/provision.html"`, `REQUIRES esp_http_server net`, `PRIV_REQUIRES json brew_model brew_timer app_update`) and public header `components/web/include/web_server.h` per `contracts/net-web-api.md §3`
- [X] T004 [P] Create internal UI presenter header `components/ui/ui_wifi.h` per `contracts/net-web-api.md §5` and register `"ui_wifi.c"` + `REQUIRES net` in `components/ui/CMakeLists.txt`

---

## Phase 2: Foundational (Blocking Prerequisites)

**Purpose**: Core networking primitives, captive DNS responder, and shared Turkish UI strings/styles that all user stories depend on.

**⚠️ CRITICAL**: No user story work can begin until this phase is complete.

- [X] T005 [P] Implement UDP/53 captive DNS responder in `components/net/captive_dns.c` (Core-0 FreeRTOS task with 500 ms `SO_RCVTIMEO` for clean stop, replying `192.168.4.1` TTL 60 to A/ANY queries and empty `NOERROR` to AAAA/HTTPS queries, `research.md R4`)
- [X] T006 [P] Add all Wi-Fi Turkish UI strings (`UI_STR_WIFI_*`) to `components/ui/ui_strings.h` and `components/ui/ui_strings.c` per `contracts/net-web-api.md §6` (`FR-2`, `AC-8`)
- [X] T007 [P] Add shared Wi-Fi toast pill style (`ui_style_wifi_toast`) and danger action button style (`ui_style_btn_danger`) to `components/ui/ui_theme.h` and `components/ui/ui_theme.c` (`docs/design/ui-spec.md §3.2, §7`)
- [X] T008 Implement foundational `components/net/wifi_mgr.c` scaffolding: `NET_EVENT` base and internal `NET_INTERNAL_EVENT` (`NET_CMD_*`) command dispatcher serialized on Core-0 `sys_evt` (`research.md R11`), static mutex and `wifi_mgr_status_t` snapshot (`wifi_mgr_get_status()`), deterministic `TeaTimer-XXXX` SSID and SHA-256 unambiguous Base32 8-char WPA2 password derivation (`research.md R3`), boot credential check via `esp_wifi_init()` + `esp_wifi_get_config()` followed immediately by `esp_wifi_set_storage(WIFI_STORAGE_RAM)` for zero spurious NVS writes (`research.md R1`), SoftAP (`192.168.4.1/24`, ch 1, max 2 clients, `WIFI_MODE_APSTA`) start/stop helpers coupled with `captive_dns_start()`/`stop()`, and `esp_event` registration

**Checkpoint**: Core `net` infrastructure, captive DNS, and shared UI strings/styles are in place.

---

## Phase 3: User Story 1 - First-boot hotspot and on-screen setup banner (Priority: P1) 🎯 MVP

**Goal**: On first boot with empty credentials, start `TeaTimer-XXXX` WPA2 SoftAP asynchronously without slowing boot (`< 2 s`) and display the dismissible Turkish setup banner (with password and optional QR code) on the main screen (`FR-19`, `Q2`, `Q3`, `AC-13`, `AC-28`).

**Independent Test**: Erase NVS (`0x9000` `0x6000`), boot device, verify `< 2 s` first frame, verify `TeaTimer-XXXX` WPA2 AP appears on a phone using the screen's 8-char password, dismiss banner with `"Kapat"` and verify Start/Reset work.

- [X] T009 [US1] Implement `AP_PROVISIONING` boot entry and initial warm async network scan (~1 s after AP start, cached deduplicated up to 20 entries sorted by RSSI desc, active dwell ≤120 ms/ch, `wifi_mgr_scan()`) in `components/net/wifi_mgr.c` (`FR-19`, `research.md R2/R5`)
- [X] T010 [US1] Wire `wifi_mgr_start()` and `web_server_start()` into `main/main.c` (strictly *after* `ui_main_create()` so first frame stays `< 2 s`) and add `net web` to `REQUIRES` in `main/CMakeLists.txt` (`docs/design/technical-spec.md §5`, `NFR-2`, `AC-28`)
- [X] T011 [US1] Implement the dismissible Design B provisioning banner modal card (single-instance guard, dismisses any active Wi-Fi toast on open, title, `"Wi-Fi kurulumu: TeaTimer-XXXX ağına bağlanın"`, `"Şifre: XXXXXXXX"`, `"Kapat"` button ≥48 px, clickable backdrop dismiss, and `#if CONFIG_LV_USE_QRCODE` 136×136 QR code `WIFI:T:WPA;S:...;P:...;;`) in `components/ui/ui_wifi.c` (`FR-19`, `Q2`, `Q3`, `data-model.md §4`)

**Checkpoint**: First boot opens WPA2 SoftAP `TeaTimer-XXXX` and displays the dismissible Turkish banner + QR code in `< 2 s` with 0 NVS writes.

---

## Phase 4: User Story 2 - Captive portal Wi-Fi setup page on Android and iOS (Priority: P1)

**Goal**: Joining `TeaTimer-XXXX` from Android or iOS automatically opens an offline Turkish Wi-Fi setup page listing nearby scanned networks, manual SSID input, password input, and Save (`FR-20`, `FR-26`, `FR-28`, `AC-13`).

**Independent Test**: Join `TeaTimer-XXXX` from Android and iOS with no internet; confirm captive portal sheet opens automatically, lists nearby 2.4 GHz SSIDs, refreshes scan cleanly, and lets a user select an SSID or type one manually.

- [X] T012 [P] [US2] Create self-contained mobile-first Turkish setup page `components/web/www/provision.html` (vanilla JS `fetch()`, zero external CDN/fonts/assets, `< 10 KB`, scanned network list with signal bars & lock icon, `"Yenile"` scan button, manual SSID + password form allowing empty password for open networks, Save button, and live status/error display) (`FR-20`, `FR-26`, `AC-13`)
- [X] T013 [US2] Implement `components/web/web_server.c` (`web_server_start()`/`stop()` on Core 0, `max_uri_handlers = 12`, `lru_purge_enable = true`): `GET /` serving embedded `provision.html`, captive-probe 302 redirects (`/generate_204`, `/gen_204`, `/hotspot-detect.html`, `/connecttest.txt`, `/ncsi.txt`) + custom `HTTPD_404_NOT_FOUND` 302 redirect when `ap_active`, `GET /api/wifi/scan` (`?refresh=1` support), and `GET /api/status` (full Slice 06/08-compatible JSON shape from `contracts/net-web-api.md §4`) (`FR-20`, `FR-28`, `research.md R4`)

**Checkpoint**: Android and iOS captive portals auto-open `provision.html` offline and populate scanned SSIDs via `/api/wifi/scan`.

---

## Phase 5: User Story 3 - Connect, verify credentials, show IP, and turn off hotspot (Priority: P1)

**Goal**: Submitting credentials tests STA in `APSTA` mode; success persists credentials to `WIFI_STORAGE_FLASH` (logged), shows IP on page and screen, and turns off AP after ~30 s; wrong password or 20 s timeout shows a clear Turkish error and keeps AP up with 0 NVS writes (`FR-21`, `AC-14`, `AC-15`, `AC-29`).

**Independent Test**: Submit wrong password (error in `≤ 20 s`, AP stays up, 0 NVS writes); then submit valid credentials (connects, IP shown on page and screen, AP stops after ~30 s, reconnects after power cycle).

- [X] T014 [US3] Implement non-blocking `wifi_mgr_set_credentials(ssid, pw)` (dispatched via `NET_CMD_SET_CREDS` onto Core-0 `sys_evt`), `WIFI_MGR_STATE_TESTING`, 20-second `esp_timer` posting `NET_CMD_TEST_TIMEOUT`, fast 2-attempt auth/no-AP failure detection (`FAIL_AUTH`/`FAIL_NO_AP`/`FAIL_TIMEOUT`) restoring `AP_PROVISIONING`, `APSTA_FALLBACK`, or `STA_CONNECTING` (with previous saved creds and 0 NVS writes on failure), logged `WIFI_STORAGE_FLASH` save on `IP_EVENT_STA_GOT_IP`, and 30-second AP auto-shutdown `esp_timer` posting `NET_CMD_AP_OFF` (`captive_dns_stop()` + `WIFI_MODE_STA`) in `components/net/wifi_mgr.c` (`FR-21`, `AC-14`, `AC-15`, `research.md R1/R6/R11`)
- [X] T015 [US3] Add `POST /api/wifi` handler in `components/web/web_server.c` (1 KB request body limit, `cJSON` parsing, validation of `ssid` 1–32 bytes and `password` empty or 8–63 bytes returning `400 {"error":"..."}`, `409` if already testing, `202 {"status":"connecting"}` on start) (`FR-21`, `FR-28`, `data-model.md §3`)
- [X] T016 [US3] Wire Save button submission (disabling button against double-submit) and 1-second `/api/status` polling loop (tolerating transient `fetch()` network errors for up to 25 s during APSTA channel switch, with a fallback hint if the hotspot drops after success) in `components/web/www/provision.html` to display either the new local IP + 30 s AP-shutdown notice on success or the Turkish error message on `fail_auth`/`fail_no_ap`/`fail_timeout` (`FR-21`, `AC-14`, `AC-15`, `research.md R11`)
- [X] T017 [US3] Auto-dismiss any open provisioning banner on `got_ip_event` and auto-show the 3-second connected IP+SSID toast when connecting from provisioning, credential testing, or fallback recovery in `components/ui/ui_wifi.c` (`FR-21`, `AC-14`, `contracts/net-web-api.md §5`)

**Checkpoint**: End-to-end provisioning works for both wrong-password retry and valid-credential persistence across reboot.

---

## Phase 6: User Story 4 - Automatic reconnection with backoff and 2-minute fallback hotspot (Priority: P1)

**Goal**: Subsequent boots reconnect automatically with exponential backoff (`1, 2, 4, 8, 16, 32, 60 s`), open fallback AP (`APSTA_FALLBACK`) after 120 s while continuing retries, and automatically connect + turn off fallback AP after ~30 s when the router returns (`FR-22`, `AC-16`, `AC-29`).

**Independent Test**: Turn router off, reboot device, observe exponential backoff logs with 0 NVS writes, observe fallback AP at 120 s, turn router back on, confirm automatic reconnect and 30 s AP shutdown.

- [X] T018 [US4] Implement `STA_CONNECTING` boot path, exponential backoff `esp_timer` posting `NET_CMD_RECONNECT` (`1, 2, 4, 8, 16, 32, 60 s` cap, reset on `GOT_IP`), 120-second fallback `esp_timer` posting `NET_CMD_FALLBACK` to transition to `WIFI_MGR_STATE_APSTA_FALLBACK` (starting SoftAP + `captive_dns` on Core-0 `sys_evt` while preserving STA backoff retries and pausing retries only during active scans or tests), disconnect-from-`STA_CONNECTED` handling (`NET_EVENT_LOST_IP`), and automatic 30-second AP-off timer upon background recovery in `components/net/wifi_mgr.c` (`FR-22`, `AC-16`, `data-model.md §1`, `research.md R11`)

**Checkpoint**: Device survives router outages unattended, opens fallback AP at 120 s, and recovers cleanly when the router returns.

---

## Phase 7: User Story 5 - Header Wi-Fi status icon and tap information (Priority: P1)

**Goal**: Display all four Wi-Fi header icon states (muted + `"AP"` badge, 1 Hz blinking, steady connected green, warning icon) driven via atomic `NET_EVENT` flags in the 250 ms `lv_timer`, with contextual short-tap banner/toast feedback (`FR-24`, `D3`, `docs/design/ui-spec.md §2, §6`).

**Independent Test**: Observe the 56×56 header Wi-Fi icon and tap it in `AP_PROVISIONING`, `STA_CONNECTING`, `STA_CONNECTED`, and `APSTA_FALLBACK`, verifying exact icon/badge/blink visuals and tap outputs.

- [X] T019 [US5] Implement `ui_wifi_init()`, change-cached header icon/badge presentation (muted Wi-Fi + `"AP"`, 1 Hz opacity `lv_anim` blinking when connecting/testing, steady `UI_COLOR_OK` when connected, `LV_SYMBOL_WARNING` in `UI_COLOR_WARN` when in fallback), short-tap handler (open provisioning banner when AP active; show 3 s connecting SSID toast or 3 s IP+SSID toast otherwise), and non-blocking 3 s toast pill in `components/ui/ui_wifi.c` (`FR-24`, `docs/design/ui-spec.md §2, §3.2`)
- [X] T020 [US5] Wire header Wi-Fi button handle, `NET_EVENT` handler setting `atomic_bool` `s_net_dirty`/`s_net_got_ip` (zero LVGL calls in handler), and 250 ms `refresh_timer_cb()` drain calling `wifi_mgr_get_status()` + `ui_wifi_update()` in `components/ui/ui_main.c` (`Constitution III`, `FR-24`, `FR-25`)

**Checkpoint**: Header icon and tap toasts accurately reflect all four Wi-Fi states in real time with zero cross-thread LVGL calls.

---

## Phase 8: User Story 6 - Forget saved Wi-Fi via 3-second long press and confirmation (Priority: P2)

**Goal**: Holding the header Wi-Fi icon for 3 seconds opens a Turkish confirmation dialog; confirming erases stored credentials from `WIFI_STORAGE_FLASH` (logged), disconnects, and starts `AP_PROVISIONING` without disturbing any active brew (`FR-23`, `AC-17`).

**Independent Test**: Hold Wi-Fi icon for 3 s, tap **İptal** (unchanged); hold 3 s again while a brew runs, tap **Unut** (brew keeps ticking, AP starts, banner shows, reboot stays unconfigured).

- [X] T021 [US6] Implement non-blocking `wifi_mgr_forget()` in `components/net/wifi_mgr.c` (posts `NET_CMD_FORGET` and returns in `< 1 ms`; Core-0 `sys_evt` handler cancels active timers/tests, logs and clears STA config in `WIFI_STORAGE_FLASH`, restores `WIFI_STORAGE_RAM`, disconnects STA, transitions immediately to `WIFI_MGR_STATE_AP_PROVISIONING`, starts SoftAP + `captive_dns`, and emits `NET_EVENT_STATE_CHANGED`) (`FR-23`, `AC-17`, `research.md R1/R11`)
- [X] T022 [P] [US6] Add `POST /api/wifi/forget` handler calling `wifi_mgr_forget()` and returning `200 {"ok":true}` in `components/web/web_server.c` (`docs/design/technical-spec.md §4.5`, `contracts/net-web-api.md §4`)
- [X] T023 [US6] Implement widget-scoped 3000 ms press-hold `lv_timer` (preserving 400 ms settings spinners), short-tap suppression after long-press, no-op guard when `!has_creds`, and single-instance Design B modal confirmation dialog (dismissing any active Wi-Fi toast or provisioning banner on open, `"Wi-Fi ağını unut?"`, **İptal** / **Unut** ≥48 px buttons calling `wifi_mgr_forget()`) in `components/ui/ui_wifi.c` (`FR-23`, `AC-17`, `research.md R7`, `data-model.md §4`)

**Checkpoint**: 3-second hold confirmation forgets credentials cleanly both on-device and via `/api/wifi/forget` without affecting running brews.

---

## Phase 9: User Story 7 - Non-blocking UI and drift-free display during Wi-Fi activity (Priority: P1)

**Goal**: Instrument UI timer stall gap for quantitative `AC-18` proof (`< 100 ms` max stall), verify Core-0/Core-1 task separation, and prepare for the 30-minute display stability soak (`FR-25`, `NFR-1`, `NFR-2`, `AC-18`, `AC-19`, `AC-28`).

**Independent Test**: Run with `CONFIG_TEA_UI_PERF_LOG=y` during scanning, connecting, failing, and polling; verify `max_stall_ms < 100 ms` and `< 2 s` boot-to-first-frame, then run 30-minute `/api/status` soak inspecting display for drift/flicker.

- [X] T024 [US7] Extend `CONFIG_TEA_UI_PERF_LOG` in `components/ui/ui_main.c` to measure and log `max_stall_ms` (maximum excess inter-invocation gap beyond the 250 ms `refresh_timer_cb` period) alongside `refresh max/avg us` (`AC-18`, `research.md R10`)

**Checkpoint**: Quantitative UI stall instrumentation ready for device testing.

---

## Phase 10: Polish & Cross-Cutting Concerns

**Purpose**: Component documentation, host tests, zero-warning firmware build, static Constitution audits, and on-device hardware acceptance run (`AC-13`–`AC-19`, `AC-8`, `AC-28`, `AC-29`).

- [X] T025 [P] Write component documentation in `components/net/README.md`, `components/web/README.md`, and update `components/ui/README.md` to cover Wi-Fi state machine, REST/captive endpoints, and Wi-Fi UI overlays
- [X] T026 Run host unit tests (`cmake --build build-host` + `ctest --test-dir build-host --output-on-failure`) and verify all 42 `brew_model` tests pass unchanged (`AC-26`, `Constitution II`)
- [X] T027 Run `idf.py build` and verify zero compiler warnings across all app components (`net`, `web`, `ui`, `main`, `settings`, `brew_timer`, `brew_model`, `board`) and run static Constitution audits (zero `lv_*` outside `components/ui/`, zero non-ASCII UI string literals outside `ui_strings.c` and `provision.html`, untouched `components/board/` and `managed_components/`) (`AC-27`, `AC-30`, `Constitution III/IV/VI`)
- [X] T028 Flash device over CH343 UART after NVS erase and execute `specs/007-wifi-provisioning/quickstart.md` scenarios (`AC-13`–`AC-19`, `AC-8`, `AC-28`, `AC-29`), applying `hardware.md §8` mitigation ladder only if `AC-19` shows drift, and record results (including Android/iOS phone models & OS versions and soak outcome) in `specs/007-wifi-provisioning/quickstart.md` and `specs/007-wifi-provisioning/research.md`

---

## Dependencies & Execution Order

### Phase Dependencies

- **Phase 1 (Setup)**: Starts immediately (`T001`–`T004`; `T002`/`T003`/`T004` run in parallel).
- **Phase 2 (Foundational)**: Depends on Phase 1 (`T005`, `T006`, `T007` run in parallel; `T008` completes the `net` core). **BLOCKS all user stories.**
- **Phase 3 (US1 - P1, MVP)**: Depends on Phase 2 (`T009` → `T010`, `T011`).
- **Phase 4 (US2 - P1)**: Depends on Phase 2 (`T012` parallel with `T011`; `T013` depends on `T009` scan API and `T012` HTML).
- **Phase 5 (US3 - P1)**: Depends on Phase 3 & Phase 4 (`T014` → `T015`, `T016`, `T017`).
- **Phase 6 (US4 - P1)**: Depends on `T008`/`T014` (`T018` extends `wifi_mgr.c`).
- **Phase 7 (US5 - P1)**: Depends on `T011`/`T017` (`T019` → `T020`).
- **Phase 8 (US6 - P2)**: Depends on `T014`/`T019` (`T021` → `T022`, `T023`; `T022` parallel with `T023`).
- **Phase 9 (US7 - P1)**: Depends on `T020` (`T024` instruments `ui_main.c`).
- **Phase 10 (Polish & Device Check)**: Depends on all stories complete (`T025` parallel; then `T026`, `T027`, `T028`).

### Parallel Opportunities

- **Phase 1**: `T002` (`components/net/`), `T003` (`components/web/`), and `T004` (`components/ui/ui_wifi.h`) touch independent directories.
- **Phase 2**: `T005` (`captive_dns.c`), `T006` (`ui_strings.c/.h`), and `T007` (`ui_theme.c/.h`) are completely independent.
- **Phase 3–4**: `T011` (`ui_wifi.c` banner) and `T012` (`provision.html`) can be authored in parallel with `T009` (`wifi_mgr.c`).
- **Phase 8**: `T022` (`web_server.c` forget endpoint) and `T023` (`ui_wifi.c` 3 s hold dialog) can proceed in parallel once `T021` (`wifi_mgr_forget`) exists.

```text
# Example parallel batch in Phase 2:
T005 components/net/captive_dns.c
T006 components/ui/ui_strings.h + ui_strings.c
T007 components/ui/ui_theme.h + ui_theme.c
```

## Implementation Strategy

### Recommended Order (State Machine First, Then Web, Then UI)

1. Complete **Phase 1 + Phase 2** (Setup + Foundational).
2. Complete **Core `components/net` (`T009`, `T014`, `T018`, `T021`)** so the entire Wi-Fi state machine is cohesive and log-verified before wiring UI (`docs/slices/06-wifi-provisioning.md` guidance).
3. Complete **Core `components/web` (`T012`, `T013`, `T015`, `T016`, `T022`)** and **`main/main.c` (`T010`)**.
4. Complete **Core `components/ui` (`T011`, `T017`, `T019`, `T020`, `T023`, `T024`)**.
5. Complete **Phase 10 (`T025`–`T028`)**: docs, host tests, zero-warning build, static Constitution check, and full hardware verification (`AC-13`–`AC-19`, `AC-8`, `AC-28`, `AC-29`).

### MVP Scope

**Phase 1 + Phase 2 + Phase 3 (US1)** alone delivers a bootable `< 2 s` device opening its MAC-derived WPA2 hotspot with the dismissible Turkish on-screen banner and QR code. Adding **Phase 4 + Phase 5 (US2 + US3)** delivers full end-to-end phone provisioning.
