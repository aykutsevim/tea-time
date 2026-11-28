# components/net

Wi-Fi provisioning state machine and captive-portal DNS responder (Core 0, no LVGL).

## Files

| File | Role |
|---|---|
| `include/wifi_mgr.h` | Public API (`wifi_mgr_start`, `wifi_mgr_get_status`, `wifi_mgr_set_credentials`, `wifi_mgr_forget`, `wifi_mgr_scan`), `NET_EVENT` base, status/scan structs |
| `wifi_mgr.c` | STA/AP/APSTA state machine serialized on Core-0 `sys_evt`, MAC-derived WPA2 SoftAP (`TeaTimer-XXXX`), `1..60 s` exponential backoff, 120 s fallback AP, 20 s credential test, 30 s AP auto-off, RAM-default storage for zero spurious NVS writes |
| `include/captive_dns.h` | Captive DNS responder start/stop API |
| `captive_dns.c` | UDP/53 responder pinned to Core 0 answering A/ANY with `192.168.4.1` and empty `NOERROR` for AAAA/HTTPS queries |
| `include/time_sync.h` | `TIME_EVENT` base (`TIME_EVENT_SYNCED`, `TIME_EVENT_TZ_CHANGED`), `time_sync_start()`, `time_sync_is_valid()`, `time_sync_set_tz()` |
| `time_sync.c` | `esp_netif_sntp` (`pool.ntp.org` + `time.google.com`, started on `NET_EVENT_GOT_IP`, hourly resync) and POSIX TZ (`setenv`/`tzset`) management |

## Threading & NVS Discipline

- Every `esp_wifi_*` call, `WIFI_STORAGE_FLASH` write, and `captive_dns` start/stop executes serially on the Core-0 default event loop (`sys_evt`).
- `wifi_mgr_set_credentials()`, `wifi_mgr_forget()`, and all `esp_timer` callbacks only post internal command events and return in `< 1 ms`, keeping the LVGL task (Core 1) and `esp_timer` task (`buzzer`) non-blocking.
- Runtime Wi-Fi storage stays in `WIFI_STORAGE_RAM` after boot load; `WIFI_STORAGE_FLASH` is enabled only when persisting verified credentials after `IP_EVENT_STA_GOT_IP` or erasing credentials on `wifi_mgr_forget()`, with every NVS write logged.
