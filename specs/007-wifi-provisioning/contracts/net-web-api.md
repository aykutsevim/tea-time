# Interface Contracts: Wi-Fi Provisioning & Web Server (Slice 06)

**Feature**: `007-wifi-provisioning` | **Date**: 2026-11-28

## 1. `components/net/include/wifi_mgr.h`

```c
#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include "esp_err.h"
#include "esp_event.h"

#ifdef __cplusplus
extern "C" {
#endif

#define WIFI_MGR_SCAN_MAX 20

ESP_EVENT_DECLARE_BASE(NET_EVENT);

typedef enum {
    NET_EVENT_STATE_CHANGED = 1,
    NET_EVENT_GOT_IP,
    NET_EVENT_LOST_IP,
} net_event_id_t;

typedef enum {
    WIFI_MGR_STATE_AP_PROVISIONING = 0,
    WIFI_MGR_STATE_STA_CONNECTING,
    WIFI_MGR_STATE_STA_CONNECTED,
    WIFI_MGR_STATE_APSTA_FALLBACK,
    WIFI_MGR_STATE_TESTING,
} wifi_mgr_state_t;

typedef enum {
    WIFI_MGR_TEST_IDLE = 0,
    WIFI_MGR_TEST_IN_PROGRESS,
    WIFI_MGR_TEST_SUCCESS,
    WIFI_MGR_TEST_FAIL_AUTH,
    WIFI_MGR_TEST_FAIL_NO_AP,
    WIFI_MGR_TEST_FAIL_TIMEOUT,
} wifi_mgr_test_result_t;

typedef struct {
    wifi_mgr_state_t state;
    bool ap_active;
    bool has_creds;
    char ssid[33];
    char ip[16];
    int8_t rssi;
    char ap_ssid[20];
    char ap_password[12];
    wifi_mgr_test_result_t test_result;
} wifi_mgr_status_t;

typedef struct {
    char ssid[33];
    int8_t rssi;
    bool auth;
} wifi_mgr_scan_entry_t;

/* Initialize Wi-Fi netifs, driver (Core 0), timers, and start state machine asynchronously.
 * Must be called after nvs_flash_init(), esp_event_loop_create_default(), esp_netif_init().
 * Zero NVS writes during start. Non-blocking. */
esp_err_t wifi_mgr_start(void);

/* Copy current Wi-Fi status snapshot under mutex. Thread-safe. No-op if out == NULL. */
void wifi_mgr_get_status(wifi_mgr_status_t *out);

/* Queue an asynchronous credential test (20 s timeout) on Core 0 via internal sys_evt command.
 * Non-blocking (< 1 ms on caller thread).
 * Returns ESP_ERR_INVALID_ARG on invalid ssid/pw, ESP_ERR_INVALID_STATE if a test is already running.
 * On success: saves credentials to WIFI_STORAGE_FLASH (logged), emits NET_EVENT_GOT_IP, turns AP off after 30 s.
 * On failure: sets test_result to FAIL_*, restores previous state (0 NVS writes), emits NET_EVENT_STATE_CHANGED. */
esp_err_t wifi_mgr_set_credentials(const char *ssid, const char *password);

/* Queue an asynchronous credential erase + AP_PROVISIONING restart on Core 0 via internal sys_evt command.
 * Strictly non-blocking (< 1 ms on caller thread — safe to call from LVGL task or HTTP task).
 * Core-0 handler erases WIFI_STORAGE_FLASH (logged), disconnects STA, and starts SoftAP + captive_dns. */
esp_err_t wifi_mgr_forget(void);

/* Populate out[0..max_entries-1] with scanned nearby networks (deduplicated, sorted by RSSI desc).
 * When force_refresh is false and cache is < 15 s old (or STA is busy connecting/testing), returns cache immediately.
 * When a fresh scan is triggered, waits up to 5 s (must be called from a non-LVGL task, e.g., HTTP handler). */
esp_err_t wifi_mgr_scan(wifi_mgr_scan_entry_t *out, size_t max_entries, size_t *out_count, bool force_refresh);

#ifdef __cplusplus
}
#endif
```

## 2. `components/net/include/captive_dns.h`

```c
#pragma once

#include <stdint.h>
#include "esp_err.h"

#ifdef __cplusplus
extern "C" {
#endif

/* Start UDP/53 captive DNS responder task pinned to Core 0, answering A/ANY queries with ipv4_be (network byte order).
 * Idempotent if already running. */
esp_err_t captive_dns_start(uint32_t ipv4_be);

/* Signal task to stop and close UDP/53 socket cleanly. Idempotent if already stopped. */
void captive_dns_stop(void);

#ifdef __cplusplus
}
#endif
```

## 3. `components/web/include/web_server.h`

```c
#pragma once

#include "esp_err.h"

#ifdef __cplusplus
extern "C" {
#endif

/* Start the single esp_http_server instance on port 80 (Core 0). Idempotent. */
esp_err_t web_server_start(void);

/* Stop the HTTP server if running. */
void web_server_stop(void);

#ifdef __cplusplus
}
#endif
```

## 4. HTTP REST & Captive Portal Contract (`components/web/web_server.c`)

Shapes conform to `docs/design/technical-spec.md §4.5` so Slice 08 extends without breaking changes. All JSON responses include `Content-Type: application/json; charset=utf-8` and `Cache-Control: no-store`.

| Method | Path | Behavior & Response |
|---|---|---|
| `GET` | `/` | `200 text/html; charset=utf-8` — embedded `provision.html` (Turkish, vanilla JS, no external resources, `< 20 KB`). |
| `GET` | `/generate_204`, `/gen_204`, `/hotspot-detect.html`, `/connecttest.txt`, `/ncsi.txt` | When `ap_active == true`: `302 Found`, `Location: http://192.168.4.1/`, `Cache-Control: no-store`. When `ap_active == false`: `404 Not Found`. |
| `*` | Any unknown non-`/api/*` path | When `ap_active == true`: `302 Found`, `Location: http://192.168.4.1/`. Otherwise `404 Not Found`. |
| `GET` | `/api/status` | `200 OK`: `{"fw":"0.1.0","ip":"192.168.1.42","wifi":"connected","ssid":"OfficeWiFi","rssi":-55,"ap_active":false,"ap_ssid":"TeaTimer-A1B2","wifi_test":"idle","wifi_error":"","time_synced":false,"now":null,"brew":{"running":false,"elapsed_s":0,"state":"IDLE"}}`. `wifi` values: `"ap"`, `"connecting"`, `"connected"`, `"fallback"`, `"testing"`. `wifi_test` values: `"idle"`, `"testing"`, `"success"`, `"fail_auth"`, `"fail_no_ap"`, `"fail_timeout"`. |
| `GET` | `/api/wifi/scan` | Optional query `?refresh=1`. `200 OK`: `[{"ssid":"OfficeWiFi","rssi":-54,"auth":true}, ...]` (up to 20 entries, sorted by `rssi` desc). |
| `POST` | `/api/wifi` | Body (≤1024 B): `{"ssid":"OfficeWiFi","password":"secret"}` (`password` optional or `""` for open networks). Returns `202 Accepted` `{"status":"connecting"}`, or `400 {"error":"..."}` on invalid/malformed input, or `409 {"error":"..."}` if a test is already running. |
| `POST` | `/api/wifi/forget` | Erases credentials and starts AP provisioning. Returns `200 OK` `{"ok":true}`. |

## 5. `components/ui/ui_wifi.h` (Internal to `components/ui`)

```c
#pragma once

#include <stdbool.h>
#include "lvgl.h"
#include "wifi_mgr.h"

/* Attach Wi-Fi presenter to the header Wi-Fi button created by ui_main.c.
 * Creates the "AP" badge child and registers short-tap + 3 s long-press handlers. */
void ui_wifi_init(lv_obj_t *wifi_btn);

/* Apply latest Wi-Fi snapshot on the LVGL task (only updates widgets on change).
 * When got_ip_event is true, auto-dismisses any open provisioning banner, and auto-shows the 3 s connected IP+SSID
 * toast whenever connecting from provisioning, credential testing, or fallback recovery (routine silent boot
 * reconnects stay unobtrusive; tapping the connected icon always shows IP+SSID for 3 s). */
void ui_wifi_update(const wifi_mgr_status_t *st, bool got_ip_event);
```

## 6. Turkish UI Strings Added to `components/ui/ui_strings.h/.c`

| Symbol | Turkish Text | Used In |
|---|---|---|
| `UI_STR_WIFI_AP_BADGE` | `"AP"` | Header muted Wi-Fi badge |
| `UI_STR_WIFI_BANNER_TITLE` | `"Wi-Fi Kurulumu"` | Provisioning banner card title |
| `UI_STR_WIFI_BANNER_MSG_FMT` | `"Wi-Fi kurulumu: %s ağına bağlanın"` | Provisioning banner (`FR-19`) |
| `UI_STR_WIFI_BANNER_PASS_FMT` | `"Şifre: %s"` | Provisioning banner password line (`Q2`) |
| `UI_STR_WIFI_BANNER_CLOSE` | `"Kapat"` | Provisioning banner dismiss button |
| `UI_STR_WIFI_TOAST_CONNECTED_FMT` | `"%s\nIP: %s"` | Connected tap / post-provisioning 3 s toast |
| `UI_STR_WIFI_TOAST_CONNECTING_FMT` | `"Bağlanıyor: %s"` | Connecting tap 3 s toast |
| `UI_STR_WIFI_FORGET_TITLE` | `"Wi-Fi ağını unut?"` | 3 s long-press confirmation dialog title |
| `UI_STR_WIFI_FORGET_BODY` | `"Kayıtlı ağ silinecek ve kurulum ağı açılacak."` | Confirmation dialog body |
| `UI_STR_WIFI_FORGET_CANCEL` | `"İptal"` | Confirmation dialog cancel button |
| `UI_STR_WIFI_FORGET_CONFIRM` | `"Unut"` | Confirmation dialog confirm button |
