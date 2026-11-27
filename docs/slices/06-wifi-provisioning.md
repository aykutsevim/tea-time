# Slice 06 — Wi-Fi provisioning by hotspot (M5)

**Feature short name:** `wifi-provisioning` · **Depends on:** 04 · **Parallel with:** 05
**Goal:** the device joins the office Wi-Fi through a SoftAP captive portal, reconnects on later boots, falls back to the hotspot when the network is gone, and shows its Wi-Fi state on the main screen — without ever freezing the UI or the timer.
**Requirements:** FR-19 … FR-25; Q2 (WPA2, MAC-derived password), Q3 (QR optional); AC-13 … AC-19.

## `/speckit-specify` prompt

```text
Feature: Wi-Fi setup through a device hotspot, and Wi-Fi status on the main screen.

Why: the device needs the office network to get the time from the internet and to serve its settings page, but it has no keyboard. People set it up from their phone, the same way as most smart devices.

Stories:
- P1 — First boot (no saved network): the device opens a hotspot "TeaTimer-XXXX" (last 2 MAC bytes), protected with an 8-character password derived from the MAC, and the main screen shows a banner: "Wi-Fi kurulumu: TeaTimer-XXXX ağına bağlanın" with the password. Optionally a QR code to join (FR-19, Q2, Q3, AC-13).
- P1 — When my phone joins the hotspot, the setup page opens automatically (captive portal, Android and iOS). It lists nearby networks, has a manual network-name field and a password field, and a Save button. The page works without internet (FR-20, AC-13).
- P1 — After Save the device tries the network. On success it shows the new address on the page and on the screen, remembers the network, and turns the hotspot off after about 30 s. On a wrong password or no address within 20 s, the page shows an error and the hotspot stays up (FR-21, AC-14, AC-15).
- P1 — On later boots it reconnects automatically, retrying with growing waits (1, 2, 4 … 60 s). If still not connected after 2 minutes, it opens the hotspot again while it keeps retrying; when the router comes back it connects (FR-22, AC-16).
- P1 — The Wi-Fi icon in the header shows: not configured / hotspot active (muted + "AP"), connecting (blinking), connected (normal; tap shows address and network name for 3 s), failed / fallback hotspot (warning icon; tap shows banner info) (FR-24, docs/design/ui-spec.md §2).
- P2 — Holding the Wi-Fi icon for 3 s, then confirming, forgets the network and starts the hotspot (FR-23, AC-17).
- P1 — Wi-Fi activity never freezes the screen or the brew timer (no freeze longer than 100 ms), and the display shows no drift or flicker during 30 minutes of Wi-Fi use (FR-25, AC-18, AC-19).

Out of scope: internet time, the full settings web page (only the minimal Wi-Fi setup page here), web authentication (Q5: none in v1).
```

## `/speckit-plan` prompt

```text
Implementation plan for wifi-provisioning:

- components/net/wifi_mgr.c/.h: state machine from docs/design/technical-spec.md §4.4 (NO_CREDS → AP_PROVISIONING; HAS_CREDS → STA_CONNECTING → STA_CONNECTED; STA_CONNECTING > 120 s → APSTA_FALLBACK; testing creds in APSTA). Credentials stored only by the Wi-Fi driver (WIFI_STORAGE_FLASH), never in the "teatimer" namespace. Backoff 1,2,4…60 s via esp_timer. Emits esp_event NET_EVENT_{STATE_CHANGED, GOT_IP, LOST_IP} and exposes wifi_mgr_get_status() (state, ssid, ip, rssi, ap_ssid, ap_password) as a copy under a mutex. API: wifi_mgr_start(), wifi_mgr_set_credentials(ssid, pw) (async, result via status), wifi_mgr_forget(), wifi_mgr_scan() (cached results).
- SoftAP: SSID TeaTimer-%02X%02X, WPA2-PSK with password derived from the MAC (8 chars, e.g. base32 of a hash of the MAC), channel 1, max 2 clients, 192.168.4.1/24. AP turns off 30 s after STA success.
- components/net/captive_dns.c: UDP/53 task answering every A query with 192.168.4.1; started/stopped with the AP.
- components/web/ (minimal for this slice): esp_http_server started once (web_server_start()); handlers: GET / → embedded provisioning page (www/provision.html, vanilla JS, no CDN, Turkish), GET /api/wifi/scan, POST /api/wifi (202, async), GET /api/status (wifi part only), POST /api/wifi/forget; captive detection paths /generate_204, /hotspot-detect.html, /connecttest.txt, /ncsi.txt → 302 to http://192.168.4.1/; unknown paths in AP mode → 302 too. cJSON, request body limit 1 KB. Shapes as docs/design/technical-spec.md §4.5 so slice 08 extends rather than replaces them.
- UI: NET events only set atomic flags; the 250 ms UI lv_timer reads wifi_mgr_get_status() and updates the icon (blink via lv_anim at 1 Hz), banner (lv_layer_top, password shown, optional lv_qrcode if CONFIG_LV_USE_QRCODE with WIFI:T:WPA;S:<ssid>;P:<pw>;;), tap toast, and the long-press (3 s, LV_EVENT_LONG_PRESSED with long_press_time adjusted on that object) → confirmation dialog → wifi_mgr_forget().
- Tasks/cores: Wi-Fi on core 0, LVGL on core 1 (docs/design/technical-spec.md §5). sdkconfig: ESP_WIFI_SOFTAP_SUPPORT, SPIRAM_TRY_ALLOCATE_WIFI_LWIP, HTTPD_MAX_REQ_HDR_LEN=1024, LWIP_MAX_SOCKETS=16.
- Display drift: follow the mitigation ladder in docs/hardware/hardware.md §8 only if AC-19 fails; record what was needed in research.md.
- Testing (quickstart.md): AC-13 on Android and iOS, AC-14 incl. reboot, AC-15, AC-16 (router off at boot, back on), AC-17, AC-18 (log max UI timer gap while connecting/scanning), AC-19 (30-minute soak with traffic, e.g. repeated /api/status polling).
```

## Notes for tasks / implement
- Use `/speckit-checklist` for network edge cases (AP+STA same channel, scan while AP clients connected, Save twice, empty password networks).
- Get the state machine right with logs before adding UI.

## Done when
- AC-13 … AC-19 pass on the board; phone models/OS versions used are recorded in `quickstart.md`.
