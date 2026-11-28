# Data Model: Wi-Fi Provisioning & Main-Screen Status (Slice 06)

**Feature**: `007-wifi-provisioning` | **Date**: 2026-11-28

## 1. Wi-Fi Manager State Machine (`components/net/wifi_mgr.c`)

### States (`wifi_mgr_state_t`)

| Value | Name | Wi-Fi Mode | AP Active | Captive DNS | Header Icon | Description |
|---|---|---|---|---|---|---|
| `0` | `WIFI_MGR_STATE_AP_PROVISIONING` | `APSTA` (STA idle) | Yes | Running | Muted Wi-Fi + `"AP"` | No saved credentials; waiting for user via captive portal (`FR-19`). |
| `1` | `WIFI_MGR_STATE_STA_CONNECTING` | `STA` | No | Stopped | Blinking Wi-Fi (1 Hz) | Saved credentials exist; connecting with backoff `1..60 s` (`FR-22`). |
| `2` | `WIFI_MGR_STATE_STA_CONNECTED` | `STA` (or `APSTA` during 30 s AP hold) | Optional (`ap_active`) | Follows `ap_active` | Steady Wi-Fi (`ok` `#7FC79A`) | Connected with valid IPv4 lease (`FR-21`, `FR-24`). |
| `3` | `WIFI_MGR_STATE_APSTA_FALLBACK` | `APSTA` | Yes | Running | Warning icon (`warn` `#F2B866`) | Unconnected for `> 120 s`; AP open for re-provisioning while STA retries (`FR-22`). |
| `4` | `WIFI_MGR_STATE_TESTING` | `APSTA` | Yes | Running | Blinking Wi-Fi (1 Hz) | Testing user-submitted credentials (20 s timeout) while AP stays up (`FR-21`). |

### Transitions

All transitions, `esp_wifi_*` calls, `WIFI_STORAGE_FLASH` writes, and `captive_dns` start/stop calls execute serially on the Core-0 default `esp_event` loop (`sys_evt`). Public command APIs (`wifi_mgr_set_credentials`, `wifi_mgr_forget`) and `esp_timer` callbacks only post internal `NET_CMD_*` events and return in `< 1 ms`.

```text
Boot:
  - saved SSID empty  --> AP_PROVISIONING (start SoftAP + captive_dns + initial async scan)
  - saved SSID exists --> STA_CONNECTING  (start STA connect + 120 s fallback timer)

From AP_PROVISIONING:
  - wifi_mgr_set_credentials(ssid, pw) --> TESTING (20 s timer, RAM STA config, esp_wifi_connect)

From STA_CONNECTING:
  - IP_EVENT_STA_GOT_IP                --> STA_CONNECTED (cancel fallback & backoff timers, emit GOT_IP)
  - WIFI_EVENT_STA_DISCONNECTED        --> schedule backoff retry (1, 2, 4, 8, 16, 32, 60 s cap)
  - 120 s fallback timer expires       --> APSTA_FALLBACK (start SoftAP + captive_dns, keep backoff retries)
  - wifi_mgr_forget()                  --> AP_PROVISIONING (erase flash STA config, stop STA, start SoftAP)

From APSTA_FALLBACK:
  - IP_EVENT_STA_GOT_IP                --> STA_CONNECTED (ap_active stays true; start 30 s AP-off timer, emit GOT_IP)
  - WIFI_EVENT_STA_DISCONNECTED        --> schedule backoff retry (up to 60 s cap)
  - wifi_mgr_set_credentials(ssid, pw) --> TESTING (pause fallback backoff, 20 s timer, RAM STA config)
  - wifi_mgr_forget()                  --> AP_PROVISIONING (erase flash STA config, cancel backoff)

From TESTING:
  - IP_EVENT_STA_GOT_IP                --> STA_CONNECTED (save creds to WIFI_STORAGE_FLASH + log, test_result=SUCCESS,
                                           if ap_active start 30 s AP-off timer, emit GOT_IP)
  - 2x auth fail / 2x no-AP / 20 s exp --> restore prev_state with 0 NVS writes:
                                             * prev AP_PROVISIONING: stay in AP_PROVISIONING (AP up)
                                             * prev APSTA_FALLBACK: restore saved STA creds to RAM, resume backoff
                                             * prev STA_CONNECTED / STA_CONNECTING: restore saved STA creds to RAM,
                                               enter STA_CONNECTING to rejoin previous network
                                           set test_result=FAIL_*, emit STATE_CHANGED
  - wifi_mgr_forget()                  --> AP_PROVISIONING (cancel test, erase flash STA config)

From STA_CONNECTED:
  - 30 s AP-off timer expires          --> stop captive_dns, switch WIFI_MODE_STA, ap_active=false, emit STATE_CHANGED
  - WIFI_EVENT_STA_DISCONNECTED / LOST --> STA_CONNECTING (reset backoff=1 s, start 120 s fallback timer, emit LOST_IP)
  - wifi_mgr_set_credentials(ssid, pw) --> TESTING (LAN re-provisioning; keep prev_state=STA_CONNECTED, 20 s timer)
  - wifi_mgr_forget()                  --> AP_PROVISIONING (erase flash STA config, disconnect, start SoftAP + captive_dns)
```

## 2. Core C Structs

### `wifi_mgr_test_result_t`
- `WIFI_MGR_TEST_IDLE` (no recent test)
- `WIFI_MGR_TEST_IN_PROGRESS` (currently testing submitted credentials)
- `WIFI_MGR_TEST_SUCCESS` (last test connected and got IP)
- `WIFI_MGR_TEST_FAIL_AUTH` (wrong password / authentication failed)
- `WIFI_MGR_TEST_FAIL_NO_AP` (target SSID not found)
- `WIFI_MGR_TEST_FAIL_TIMEOUT` (no IP address obtained within 20 s)

### `wifi_mgr_status_t` (copied out under mutex by `wifi_mgr_get_status()`)

| Field | Type | Constraints / Notes |
|---|---|---|
| `state` | `wifi_mgr_state_t` | One of the 5 states above |
| `ap_active` | `bool` | `true` whenever SoftAP + captive DNS are currently up (incl. 30 s post-success hold) |
| `has_creds` | `bool` | `true` when persistent STA credentials exist in Wi-Fi NVS |
| `ssid` | `char[33]` | Active/target STA SSID (NUL-terminated, max 32 bytes) |
| `ip` | `char[16]` | Dotted IPv4 string when connected (`"192.168.1.42"`), else `""` |
| `rssi` | `int8_t` | Current AP signal strength in dBm when connected (`0` when disconnected) |
| `ap_ssid` | `char[20]` | `"TeaTimer-XXXX"` (13 chars + NUL) |
| `ap_password` | `char[12]` | 8-char MAC-derived WPA2 password + NUL |
| `test_result` | `wifi_mgr_test_result_t` | Outcome of most recent `wifi_mgr_set_credentials()` call |

### `wifi_mgr_scan_entry_t`

| Field | Type | Constraints / Notes |
|---|---|---|
| `ssid` | `char[33]` | Unique non-empty SSID (deduplicated by strongest RSSI) |
| `rssi` | `int8_t` | Signal strength in dBm (sorted descending) |
| `auth` | `bool` | `false` for `WIFI_AUTH_OPEN`, `true` otherwise |

Max cached entries: `WIFI_MGR_SCAN_MAX = 20`.

## 3. Validation Rules

| Input | Rule | Error Response |
|---|---|---|
| `POST /api/wifi` body size | `0 < content_len <= 1024` | `400 {"error":"İstek çok büyük veya boş"}` |
| `POST /api/wifi` JSON syntax | Valid JSON object | `400 {"error":"Geçersiz JSON"}` |
| `ssid` field | Required string, `1 <= strlen <= 32` | `400 {"error":"Ağ adı 1–32 karakter olmalıdır"}` |
| `password` field | Optional string (`""` allowed for open networks); if non-empty, `8 <= strlen <= 63` (WPA/WPA2/WPA3 minimum 8 chars) | `400 {"error":"Şifre boş veya 8–63 karakter olmalıdır"}` |
| Concurrent `POST /api/wifi` | Rejected while `state == WIFI_MGR_STATE_TESTING` | `409 {"error":"Bağlantı testi zaten sürüyor"}` |

## 4. UI State & Overlay Geometry (`components/ui/ui_wifi.c`)

- **Header Wi-Fi button**: `56×56 px` at `(COL_RIGHT - CLOCK_W - 10 - 56, HEADER_LINE_Y - 56)` = `(582, 30)` — already placed in `ui_main.c`.
  - Child 0: icon label (`font_icons_20`, centred).
  - Child 1: `"AP"` badge (`font_dmsans_12b`, `UI_COLOR_MUTED`, aligned `LV_ALIGN_BOTTOM_RIGHT`, offset `(-4, -4)`), shown only in `AP_PROVISIONING`.
- **Provisioning Banner (modal card on `lv_layer_top()`)**:
  - Dimmed backdrop (`ui_style_modal_backdrop`, clickable to dismiss so user can immediately reach Başlat/Sıfırla).
  - Card: `560×260 px` centred (`ui_style_modal_card`, `bg = #211B17`, `radius = 14`), horizontal flex row when `CONFIG_LV_USE_QRCODE=y`:
    - Left column (text + dismiss button): title `"Wi-Fi Kurulumu"` (`font_dmsans_17sb`), instruction `"Wi-Fi kurulumu: TeaTimer-XXXX ağına bağlanın"` (`font_dmsans_15`, wrapped), password `"Şifre: XXXXXXXX"` (`font_dmsans_17sb`, `UI_COLOR_WARN` or `UI_COLOR_TEXT_PRIMARY`), `"Kapat"` button (`120×48 px`, `ui_style_btn_outline`).
    - Right column (`#if CONFIG_LV_USE_QRCODE`): `152×152 px` white rounded container (`padding = 8`) holding `136×136 px` `lv_qrcode` (`WIFI:T:WPA;S:TeaTimer-XXXX;P:XXXXXXXX;;`).
  - Auto-opened once upon entering `AP_PROVISIONING` (and re-opened on Wi-Fi icon tap while `ap_active`); auto-closed upon entering `STA_CONNECTED`.
- **Wi-Fi Tap / Connected Toast (non-blocking pill on `lv_layer_top()`)**:
  - `360×68 px` aligned `LV_ALIGN_TOP_RIGHT` offset `(-24, 94)` (right beneath the header line, never obscuring the Start/Reset buttons), `UI_COLOR_CARD` background, 1 px `UI_COLOR_OUTLINE` border, radius 12, clickable to dismiss early, 3000 ms auto-hide `lv_timer`.
- **Forget Wi-Fi Confirmation Dialog (modal card on `lv_layer_top()`)**:
  - Full-screen dimmed backdrop (`ui_style_modal_backdrop`, blocks background touches).
  - Card: `440×200 px` centred (`ui_style_modal_card`):
    - Title: `"Wi-Fi ağını unut?"` (`font_dmsans_17sb`)
    - Message: `"Kayıtlı ağ silinecek ve kurulum ağı açılacak."` (`font_dmsans_15`, `UI_COLOR_TEXT_SECONDARY`)
    - Action row (`48 px` tall): `[İptal]` (`116×48`, `ui_style_btn_outline`) + `[Unut]` (`116×48`, `ui_style_btn_primary` with `UI_COLOR_DANGER` bg and `UI_COLOR_BG` text).
