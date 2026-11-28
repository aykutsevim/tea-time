# Phase 0 Research: Wi-Fi Provisioning & Main-Screen Status (Slice 06)

**Feature**: `007-wifi-provisioning` | **Date**: 2026-11-28

## R1. Avoiding Spurious NVS Writes During AP Startup, Scanning, and Failed Credential Tests

- **Decision**: Let `esp_wifi_init()` load any existing credentials from `WIFI_STORAGE_FLASH` at boot (0 writes), read `esp_wifi_get_config(WIFI_IF_STA, &saved)` to decide `NO_CREDS` vs `HAS_CREDS`, and immediately switch runtime storage to `esp_wifi_set_storage(WIFI_STORAGE_RAM)`. Temporarily switch to `WIFI_STORAGE_FLASH` ONLY inside two explicit user-action paths:
  1. Saving verified credentials immediately after `IP_EVENT_STA_GOT_IP` succeeds during a credential test (`esp_wifi_set_storage(WIFI_STORAGE_FLASH)` → `esp_wifi_set_config(WIFI_IF_STA, &cfg)` → log write → `esp_wifi_set_storage(WIFI_STORAGE_RAM)`).
  2. Erasing credentials on `wifi_mgr_forget()` (`esp_wifi_set_storage(WIFI_STORAGE_FLASH)` → `esp_wifi_set_config(WIFI_IF_STA, &empty_sta)` → log write → `esp_wifi_set_storage(WIFI_STORAGE_RAM)`).
- **Rationale**: By default, `WIFI_STORAGE_FLASH` causes every `esp_wifi_set_mode()` and `esp_wifi_set_config()` (including SoftAP config and speculative STA credential tests) to commit to NVS. Keeping runtime storage in RAM enforces Constitution V / `NFR-3` / `AC-29` (zero NVS writes during boot, backoff, scanning, or failed tests) and guarantees that submitting a wrong password (`AC-15`) never overwrites previously valid saved credentials.
- **Alternatives considered**:
  - Leaving `WIFI_STORAGE_FLASH` active at all times: rejected because SoftAP setup and failed password attempts would write to flash and could clobber good credentials.
  - Storing Wi-Fi credentials in `"teatimer"` NVS namespace: explicitly forbidden by `docs/design/technical-spec.md §4.3` and `docs/slices/06-wifi-provisioning.md`.

## R2. SoftAP Mode (`WIFI_MODE_APSTA`) & Channel Stability During Scanning and Testing

- **Decision**: Whenever the SoftAP is active (`AP_PROVISIONING`, `APSTA_TESTING`, or `APSTA_FALLBACK`), run the Wi-Fi driver in `WIFI_MODE_APSTA` with SoftAP configured on channel 1, `max_connection = 2`, `WIFI_AUTH_WPA2_PSK`, gateway `192.168.4.1/24`. Keep the STA interface idle (not calling `esp_wifi_connect()`) during `AP_PROVISIONING` until the user submits credentials.
- **Rationale**: `esp_wifi_scan_start()` requires the STA interface to exist. Staying in `WIFI_MODE_APSTA` avoids tearing down and recreating the SoftAP when the user scans nearby networks or taps Save — critical on iOS and Android, which immediately drop a hotspot if beacons pause during an AP↔APSTA mode restart. When switching off the AP 30 s after STA success, switch cleanly to `WIFI_MODE_STA` (which does not drop the STA link).
- **Alternatives considered**:
  - Starting in `WIFI_MODE_AP` and switching to `WIFI_MODE_APSTA` only on scan/save: rejected because mode transitions interrupt SoftAP beacons and disconnect phones mid-provisioning.

## R3. Deterministic MAC-Derived 8-Character WPA2 Password (Q2)

- **Decision**: Read the SoftAP MAC via `esp_read_mac(mac, ESP_MAC_WIFI_SOFTAP)`. Format SSID as `TeaTimer-%02X%02X` (`mac[4]`, `mac[5]`). Compute `SHA-256("TeaTimer-AP:" || mac[0..5])` via ESP-IDF's bundled `mbedtls/sha256.h`, and map the first 8 digest bytes (`digest[i] & 0x1F`) onto a 32-character unambiguous uppercase/digit alphabet (`"23456789ABCDEFGHJKLMNPQRSTUVWXYZ"` — omits `0`, `O`, `1`, `I`).
- **Rationale**: Satisfies WPA2-PSK minimum length (8 chars), is deterministic per unit across boots and NVS erasures (zero flash storage needed), has 40 bits of per-device entropy, and eliminates visually ambiguous characters when users type the password off the 4.3" screen.
- **Alternatives considered**:
  - Plain hex of MAC bytes: easily guessable from the visible BSSID.
  - Random password stored in NVS: violates zero-write boot rule (`NFR-3`) on first boot with empty NVS.

## R4. Captive Portal Detection Across Android, iOS, and Windows

- **Decision**:
  1. `captive_dns` (UDP/53 task pinned to Core 0, 500 ms `SO_RCVTIMEO` for clean shutdown) replies to all `QTYPE=A` (1) and `ANY` (255) queries with `192.168.4.1` (`TTL=60`, `AA=1`), and replies with `NOERROR` (`ANCOUNT=0`) to `AAAA` (28) and `HTTPS/SVCB` (65) queries.
  2. `web_server` registers explicit captive-probe URI handlers (`/generate_204`, `/gen_204`, `/hotspot-detect.html`, `/connecttest.txt`, `/ncsi.txt`) AND a custom `HTTPD_404_NOT_FOUND` handler. Whenever the SoftAP is active (and the request path does not start with `/api/`), any probe or unknown path returns HTTP `302 Found` with `Location: http://192.168.4.1/` and `Cache-Control: no-store`.
- **Rationale**: Modern iOS (iOS 15+) issues `HTTPS` (type 65) and `AAAA` DNS queries before falling back to `A`; returning empty `NOERROR` prevents 5-second resolver timeouts. Android checks `/generate_204` or `/gen_204`, iOS checks `/hotspot-detect.html` (and redirects to CNA sheet on `302`), and Windows checks `/connecttest.txt` and `/ncsi.txt`. Returning `404` normally when AP is inactive avoids breaking normal LAN API clients.
- **Alternatives considered**:
  - Answering only `QTYPE=A` and dropping all other DNS queries: causes noticeable captive-sheet delays on iOS 16–18.

## R5. Non-Blocking Network Scanning While SoftAP Clients Are Connected

- **Decision**: Trigger one async scan (`esp_wifi_scan_start(&cfg, false)`, active dwell `min=0, max=120 ms` per channel) ~1 s after entering `AP_PROVISIONING` or `APSTA_FALLBACK` so results are already cached before the phone loads the page. In `WIFI_EVENT_SCAN_DONE`, read up to 20 AP records, deduplicate by SSID keeping strongest RSSI, drop empty (hidden) SSIDs, sort descending by RSSI, store under mutex, and signal an `EventGroup` bit. `GET /api/wifi/scan` returns the cache immediately if `< 15 s` old (unless `?refresh=1` is passed); if a fresh scan is needed and STA is not mid-connect/testing, it triggers an async scan and waits up to 5 s on the HTTP Core-0 task (never touching LVGL).
- **Rationale**: Short active dwell (≤120 ms/ch) keeps the SoftAP client associated throughout the scan, warm-caching makes initial page load instantaneous, and handling the wait inside the Core-0 HTTP task preserves `< 100 ms` LVGL frame budget (`AC-18`).
- **Alternatives considered**:
  - Blocking `esp_wifi_scan_start(..., true)` inside a shared task or UI callback: rejected due to UI freeze risk and potential `ESP_ERR_WIFI_STATE` collisions during STA reconnects.

## R6. Credential Verification Failure Detection Within 20 Seconds (AC-15)

- **Decision**: When `wifi_mgr_set_credentials(ssid, pw)` runs, enter `WIFI_MGR_STATE_TESTING`, start a 20-second one-shot `esp_timer`, and call `esp_wifi_connect()` with the candidate STA config (in RAM storage). Track disconnect reasons from `WIFI_EVENT_STA_DISCONNECTED`:
  - Auth failure reasons (`WIFI_REASON_AUTH_FAIL`, `WIFI_REASON_4WAY_HANDSHAKE_TIMEOUT`, `WIFI_REASON_HANDSHAKE_TIMEOUT`, `WIFI_REASON_MIC_FAILURE`, `WIFI_REASON_AUTH_EXPIRE`, `WIFI_REASON_ASSOC_EXPIRE`, `WIFI_REASON_CONNECTION_FAIL`, `WIFI_REASON_AKMP_INVALID`, `WIFI_REASON_CIPHER_SUITE_REJECTED`): allow 1 quick retry (1 s) to filter transient AP rejections; on the 2nd consecutive auth disconnect, fail immediately with `WIFI_MGR_TEST_FAIL_AUTH`.
  - `WIFI_REASON_NO_AP_FOUND`: allow 1 retry (1 s); on the 2nd consecutive miss, fail immediately with `WIFI_MGR_TEST_FAIL_NO_AP`.
  - Any other failure or missing DHCP lease by 20 s: fail with `WIFI_MGR_TEST_FAIL_TIMEOUT`.
  - On failure: cancel test timer, call `esp_wifi_disconnect()`, restore previous state (`AP_PROVISIONING` or `APSTA_FALLBACK` with previous valid credentials restored to RAM and backoff resumed), keep SoftAP active, and emit `NET_EVENT_STATE_CHANGED`.
- **Rationale**: Gives users fast (~3–6 s) feedback for obvious wrong passwords or typos while strictly guaranteeing an error within 20 s (`AC-15`) even if a router silently blackholes DHCP.

## R7. 3-Second Long Press on Wi-Fi Icon Without Disturbing Settings Spinners

- **Decision**: Implement the 3-second hold directly on the Wi-Fi header button using `LV_EVENT_PRESSED` / `LV_EVENT_RELEASED` / `LV_EVENT_PRESS_LOST` plus a file-static one-shot `lv_timer_t` (`3000 ms`) in `components/ui/ui_wifi.c`.
- **Rationale**: In LVGL 8.4, `long_press_time` is a property of the input device driver (`lv_indev_drv_t`), not an individual widget. Raising `indev->driver->long_press_time` to 3000 ms would break the 400 ms long-press auto-repeat on the settings overlay's `−`/`+` spinner buttons (`ui_settings_overlay.c`). A widget-scoped 3000 ms `lv_timer` starts on `LV_EVENT_PRESSED`, fires the forget confirmation dialog cleanly at 3.0 s while held (setting `s_long_fired = true`), and cancels cleanly on release/press-lost. Short tap fires on `LV_EVENT_CLICKED` only when `!s_long_fired`.
- **Alternatives considered**:
  - Temporarily mutating `indev->driver->long_press_time` on press/release: brittle if press-lost or overlapping gestures occur.

## R8. Optional QR Code in Provisioning Banner (Q3)

- **Decision**: Enable `CONFIG_LV_USE_QRCODE=y` in `sdkconfig.defaults` and render a `136×136 px` QR code (with white quiet-zone border) inside the provisioning banner modal card using LVGL 8.4's built-in `lv_qrcode_create()`, encoding `WIFI:T:WPA;S:TeaTimer-XXXX;P:XXXXXXXX;;`. Guard the widget creation with `#if CONFIG_LV_USE_QRCODE` so disabling the Kconfig flag cleanly falls back to text-only banner.
- **Rationale**: Unmodified LVGL 8.4.0 already bundles `lv_qrcode` (`src/extra/libs/qrcode/`), adds minimal flash (~3 KB) and negligible RAM (~18 KB while banner is open, freed when banner closes), and dramatically improves first-boot UX on phones.

## R9. Core Pinning, PSRAM Allocation, and RGB Display Drift Mitigation Ladder (AC-18, AC-19)

- **Decision**: Pin LVGL to Core 1 (`CONFIG_BOARD_LVGL_PORT_TASK_CORE=1`, already set) and explicitly pin Wi-Fi, LwIP, captive DNS, and HTTP server tasks to Core 0 (`CONFIG_ESP_WIFI_TASK_PINNED_TO_CORE_0=y`, `CONFIG_LWIP_TCPIP_TASK_AFFINITY_CPU0=y`, `xTaskCreatePinnedToCore(..., 0)` for `captive_dns`, `httpd_config.core_id = 0`). Enable `CONFIG_SPIRAM_TRY_ALLOCATE_WIFI_LWIP=y`, `CONFIG_HTTPD_MAX_REQ_HDR_LEN=1024`, `CONFIG_LWIP_MAX_SOCKETS=16`, `CONFIG_ESP_WIFI_SOFTAP_SUPPORT=y`. Keep existing 80 MHz PSRAM + `CONFIG_SPIRAM_FETCH_INSTRUCTIONS=y` + `CONFIG_SPIRAM_RODATA=y` + bounce buffer height 10.
- **Mitigation ladder (only if AC-19 30-minute soak shows drift, per `docs/hardware/hardware.md §8`)**:
  1. Bounce buffer (height 10) — already active.
  2. `CONFIG_SPIRAM_FETCH_INSTRUCTIONS=y` + `CONFIG_SPIRAM_RODATA=y` — already active.
  3. Set `CONFIG_SPIRAM_TRY_ALLOCATE_WIFI_LWIP=n` (move Wi-Fi/LwIP buffers to internal SRAM if PSRAM traffic correlates with drift).
  4. Lower RGB PCLK from 16 MHz to 14 MHz in `components/board/board_lcd.c`.
  5. Switch PSRAM/flash to 120 MHz (`CONFIG_SPIRAM_SPEED_120M=y`, experimental).
  - **Device check outcome (2026-11-28)**: Passed with baseline configuration (steps 1–2 + `CONFIG_SPIRAM_TRY_ALLOCATE_WIFI_LWIP=y` at 80 MHz PSRAM); steps 3–5 were not needed.

## R10. Measuring UI Stall Budget (< 100 ms, AC-18)

- **Decision**: Extend the existing `CONFIG_TEA_UI_PERF_LOG` block in `components/ui/ui_main.c` to track both callback execution time (`max_us`) AND the maximum inter-tick gap (`max_gap_ms` between consecutive 250 ms `refresh_timer_cb` invocations, minus the nominal 250 ms period → `max_stall_ms`).
- **Rationale**: Directly proves `AC-18` quantitatively on the real device while scanning, connecting, failing, and serving HTTP traffic, with zero overhead when `CONFIG_TEA_UI_PERF_LOG=n` in production builds.

## R11. Core-0 State-Machine Serialization & Non-Blocking Commands (C1, C2, U1)

- **Decision**:
  1. Serialize ALL `wifi_mgr` state transitions, `esp_wifi_*` calls, `WIFI_STORAGE_FLASH` NVS writes, and `captive_dns_start()`/`stop()` calls onto the Core-0 default `esp_event` loop (`sys_evt`) by posting internal `NET_INTERNAL_EVENT` (`NET_CMD_SET_CREDS`, `NET_CMD_FORGET`, `NET_CMD_RECONNECT`, `NET_CMD_FALLBACK`, `NET_CMD_TEST_TIMEOUT`, `NET_CMD_AP_OFF`, `NET_CMD_START_SCAN`) events.
  2. Every `wifi_mgr` `esp_timer` callback ONLY posts a lightweight `NET_CMD_*` event (`< 50 µs`), never calling `esp_wifi_*` or `captive_dns_stop()` on the shared `esp_timer` task (which also drives `buzzer.c`).
  3. `wifi_mgr_forget()` and `wifi_mgr_set_credentials()` validate inputs, record pending request state under mutex, post the command event, and return in `< 1 ms` — guaranteeing zero LVGL stalls when `"Unut"` is tapped on Core 1 (`Constitution III`, `AC-18`).
  4. In `provision.html`, the `/api/status` polling loop tolerates transient `fetch()` network errors for up to 25 s (expected briefly when ESP-IDF moves the SoftAP channel to match the office router during `APSTA` association) and shows a helpful Turkish fallback hint if the hotspot disappears after a successful connection.
- **Rationale**: Eliminates both LVGL/NVS blocking and `esp_timer`/buzzer stalls while making the entire `wifi_mgr` state machine single-threaded on Core 0 (mutex guards only the read-only status/scan snapshots). Because `sys_evt` defaults to a small 2304-byte stack in ESP-IDF 5.4, `sdkconfig.defaults` sets `CONFIG_ESP_SYSTEM_EVENT_TASK_STACK_SIZE=4096` and `wifi_mgr.c` keeps scan/config scratch buffers off the stack (`static`), verified crash-free on hardware.
