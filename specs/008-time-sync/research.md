# Phase 0 Research: Internet Time Sync, Turkish Clock & Brew Resume (Slice 07)

**Feature**: `008-time-sync` | **Date**: 2026-11-28

## R1. ESP-IDF 5.4 SNTP Configuration with Primary + Fallback Servers

- **Decision**: Use `esp_netif_sntp` (`#include "esp_netif_sntp.h"`) configured with `ESP_NETIF_SNTP_DEFAULT_CONFIG_MULTIPLE(2, ESP_SNTP_SERVER_LIST("pool.ntp.org", "time.google.com"))`, `config.start = false`, `config.sync_cb = on_sntp_sync`, and set `CONFIG_LWIP_SNTP_MAX_SERVERS=2` in `sdkconfig.defaults`. Call `esp_netif_sntp_init(&config)` once in `time_sync_start()`; on `NET_EVENT_GOT_IP`, guard `esp_netif_sntp_start()` with `s_sntp_started` (starting once on first IP, or triggering an immediate restart on reconnect without double-init). Keep ESP-IDF's default 1-hour resync interval (`CONFIG_LWIP_SNTP_UPDATE_DELAY = 3600000 ms`).
- **Rationale**: ESP-IDF defaults `CONFIG_LWIP_SNTP_MAX_SERVERS` to `1`, which silently drops or rejects the second server unless raised to `2`. Starting SNTP on `NET_EVENT_GOT_IP` avoids unnecessary DNS/UDP retries during first-boot `AP_PROVISIONING` while syncing within a few seconds of connecting to an office router (`AC-20` `< 30 s`).
- **Alternatives considered**:
  - Starting SNTP unconditionally at boot: wastes retries while in SoftAP mode and produces DNS noise in `captive_dns`.

## R2. Thread-Safe `TIME_EVENT_SYNCED` Dispatch & TZ Application

- **Decision**: Inside the `esp_netif_sntp` `sync_cb(struct timeval *tv)` (which executes on LwIP's Core-0 `tcpip` task), NEVER call LVGL or NVS directly; only log the synced epoch and call `esp_event_post(TIME_EVENT, TIME_EVENT_SYNCED, NULL, 0, 0)`. Apply the POSIX TZ string via `setenv("TZ", tz, 1); tzset();` at boot inside `time_sync_start()` and immediately inside `SETTINGS_EVENT_TZ_CHANGED` (on `sys_evt`), then post `TIME_EVENT_TZ_CHANGED` so the UI and web layers refresh within one 250 ms tick.
- **Rationale**: Keeps the LwIP `tcpip` task non-blocking (never waiting on NVS flash commits during brew resume!) and keeps `brew_timer`'s `try_resume_from_nvs()` cleanly serialized on Core-0 `sys_evt` (`Constitution III`).

## R3. Pure C11 Brew-Resume Arithmetic in `components/brew_model`

- **Decision**: Add `bool brew_resume_elapsed_s(int64_t saved_start_epoch, int64_t now_epoch, uint32_t *out_elapsed_s)` and `#define BREW_RESUME_MAX_AGE_S (7u * 24u * 3600u)` (`604800u`) to `components/brew_model`, covered first by TDD host unit tests (`components/brew_model/test/test_resume.c`). It returns `true` iff `saved_start_epoch > 0 && now_epoch >= saved_start_epoch && (now_epoch - saved_start_epoch) <= BREW_RESUME_MAX_AGE_S`, writing `(uint32_t)(now_epoch - saved_start_epoch)` to `*out_elapsed_s` (when non-NULL).
- **Rationale**: Follows Constitution II (core brew-time boundary math pure and host-tested at `-1`, `0`, `max`, `max + 1`, negative/future, and overflow-safe inputs).

## R4. Brew Resume Race Conditions & Zero-Write Guarantees (`FR-14`, `NFR-3`, `AC-22`, `AC-23`, `AC-29`)

- **Decision**:
  1. `settings_clear_brew_start()` checks `if (s_brew_start == 0) return ESP_OK;` under mutex before touching NVS, guaranteeing **0 NVS writes** when resetting an unsynced brew (`AC-23`, `AC-29`).
  2. On `brew_timer_start()`, persist `brew_start = now_epoch` ONLY if `time_sync_is_valid()`; if unsynced, write **0 bytes** to NVS.
  3. On `TIME_EVENT_SYNCED` (in `brew_timer`'s Core-0 `sys_evt` handler), gate with a one-shot `s_boot_resume_done` flag so hourly SNTP resyncs are a strict 0-write no-op:
     - If `s_boot_resume_done` is already `true`: return immediately (**0 NVS writes**).
     - Set `s_boot_resume_done = true`.
     - If `s_running` is already `true` AND `s_start_epoch == 0` (user manually started an unsynced brew before the first sync): do NOT interrupt or overwrite the running brew; if a stale pre-reboot `brew_start` was sitting in NVS, erase it cleanly so future reboots don't revive it. (If `s_running && s_start_epoch > 0`, it is already a fresh synced brew — do nothing.)
     - Else if `saved > 0`: validate with `brew_resume_elapsed_s(saved, now_epoch, &elapsed_s)`. On `true`, compute `start_us = esp_timer_get_time() - (int64_t)elapsed_s * 1000000LL`, set `s_running = true`, `s_start_us = start_us`, `s_start_epoch = saved`, `s_resumed = true` (consumed once by `ui_alerts.c` via `brew_timer_take_resumed()` to suppress alerts per `FR-32`). On `false` (future or `> 7 days`), log and call `settings_clear_brew_start()`.
  4. For stage list clock times when an unsynced brew is running and SNTP later syncs mid-brew: `brew_timer_start_epoch()` returns `s_start_epoch` if started synced, OR derives `now_epoch - elapsed_s` on the fly when running + `time_sync_is_valid()` — enabling accurate stage `HH:MM` display with **0 NVS writes** (so the unsynced brew still will not resume after reboot per `FR-14`).
- **Rationale**: Eliminates every edge-case race between user taps and asynchronous SNTP arrival while strictly obeying `NFR-3` and `AC-29`.

## R5. Header Clock Layout with Small `:SS` (`font_dmmono_16`) & Zero Overlap

- **Decision**: Add `font_dmmono_16` (`DM Mono Medium 16`, `DIGITS = 0x20,0x2D,0x30-0x3A`) to `tools/gen_fonts.mjs` and regenerate `components/ui/fonts/font_dmmono_16.c` and `components/ui/fonts/README.md`. In `components/ui/ui_main.c` (`COL_X = 352`, `COL_W = 424`, `COL_RIGHT = 776`):
  - Place `s_clock` (`font_dmmono_40`, `HH:MM`) and `s_clock_sec` (`font_dmmono_16`, `:SS`, `UI_COLOR_MUTED`) inside a right-aligned `LV_FLEX_FLOW_ROW` container (`x = 626..776`, `w = 150`, `LV_FLEX_ALIGN_END`, `LV_FLEX_ALIGN_END`) so when unsynced, hiding `s_clock_sec` automatically right-aligns `"--:--"` at `x = 776`, and when synced, `"HH:MM:SS"` right-aligns cleanly at `x = 776` with `:SS` baseline-aligned to `HH:MM`.
  - Space the three header icon buttons (gear, sound, Wi-Fi) at `48 px` step (`x = 478, 526, 574`, size `48×56` with `lv_obj_set_ext_click_area(btn, 4)` so every touch target remains `56×64 px` per `D3`/`ui-spec.md §6`), leaving `126 px` (`352..478`, `140 px` to the gear glyph centre) clear for the Turkish weekday (`"Pazartesi"`) and longest Turkish date (`"27 Ağustos 2026"`).
- **Rationale**: Preserves `≥56×56` touch targets, keeps `"27 Ağustos 2026"` completely clear of the gear icon, and renders `HH:MM` + small `:SS` cleanly in Design B typography without crowding the 424 px right column.

## R6. Change-Cached 1 Hz Clock & Stage Clock-Time Updates

- **Decision**: Track `s_clock_shown_sec` (`int64_t`, initialized `-1`), `s_date_shown_yday` (`int`, initialized `-1`), and `s_stage_time_key` (`int64_t` combining effective `start_epoch` + thresholds + TZ generation counter) in `ui_main.c`. The existing 250 ms `refresh_timer_cb()` checks `time_sync_is_valid()` + `(int64_t)time(NULL)` and updates:
  - `s_clock_sec` only when the second changes;
  - `s_clock` only when minute or hour changes;
  - `s_weekday` and `s_date` only when local `tm_yday` / `tm_year` or TZ changes;
  - `s_row_time[0..4]` only when running state, effective start minute, thresholds, sync state, or TZ changes.
- **Rationale**: Minimizes LVGL redraws to a tiny `30×20` dirty rectangle once per second (`Constitution III`, `NFR-1`).

## R7. Turkish Calendar Strings Without Locale Dependency

- **Decision**: Add `ui_str_weekday[7]` (`"Pazar"` … `"Cumartesi"`, matching `struct tm.tm_wday` `0..6`) and `ui_str_month[12]` (`"Ocak"` … `"Aralık"`, matching `struct tm.tm_mon` `0..11`) plus `UI_STR_DATE_FMT` (`"%d %s %d"`) to `components/ui/ui_strings.h/.c`.
- **Rationale**: Newlib on ESP-IDF does not include Turkish `LC_TIME` locales; explicit lookup tables satisfy `FR-2`, `FR-15`, `AC-8`, and Constitution VI.
