# Interface Contracts: Time Sync & Brew Resume (Slice 07)

**Feature**: `008-time-sync` | **Date**: 2026-11-28

## 1. `components/brew_model/include/brew_model.h` (Addition)

```c
/* Maximum age (7 days = 604800 s) for resuming a persisted brew after power loss (FR-14). */
#define BREW_RESUME_MAX_AGE_S (7u * 24u * 3600u)

/* Validate and compute elapsed seconds for resuming a persisted brew from saved_start_epoch at now_epoch.
 * Returns true iff saved_start_epoch > 0, now_epoch >= saved_start_epoch, and
 * (now_epoch - saved_start_epoch) <= BREW_RESUME_MAX_AGE_S; writes elapsed seconds to *out_elapsed_s
 * (when non-NULL). Returns false (leaving *out_elapsed_s untouched) for absent, future, or > 7 d timestamps. */
bool brew_resume_elapsed_s(int64_t saved_start_epoch, int64_t now_epoch, uint32_t *out_elapsed_s);
```

## 2. `components/settings/include/settings.h` (Additions)

```c
#define SETTINGS_TZ_MAX_LEN 65u       /* max 64 POSIX TZ chars + NUL */
#define SETTINGS_TZ_DEFAULT "<+03>-3" /* Europe/Istanbul (UTC+3, no DST, FR-17) */

typedef enum {
    SETTINGS_EVENT_THRESHOLDS_CHANGED = 1,
    SETTINGS_EVENT_SOUND_CHANGED,
    SETTINGS_EVENT_QUIET_CHANGED,
    SETTINGS_EVENT_TZ_CHANGED,
} settings_event_id_t;

/* Copy active POSIX TZ string into out[0..len-1] (always NUL-terminated when len > 0). Thread-safe. */
void settings_get_tz(char *out, size_t len);

/* Validate (non-empty, 1..64 bytes), persist cfg_ver + tz atomically, log write, update memory,
 * and post SETTINGS_EVENT_TZ_CHANGED outside mutex. Returns ESP_ERR_INVALID_ARG on invalid input. */
esp_err_t settings_set_tz(const char *tz);

/* Return persisted brew start Unix epoch, or 0 if none. Thread-safe, 0 NVS writes. */
int64_t settings_get_brew_start(void);

/* Persist cfg_ver + brew_start (i64) atomically, log write, update memory. Rejects epoch <= 0. */
esp_err_t settings_set_brew_start(int64_t epoch);

/* Erase persisted brew_start key and commit if currently set (logged).
 * No-op with ZERO NVS writes when no brew_start is stored. */
esp_err_t settings_clear_brew_start(void);
```

## 3. `components/net/include/time_sync.h` (New)

```c
#pragma once

#include <stdbool.h>
#include <stdint.h>
#include "esp_err.h"
#include "esp_event.h"

#ifdef __cplusplus
extern "C" {
#endif

#define TIME_SYNC_VALID_EPOCH 1700000000LL

ESP_EVENT_DECLARE_BASE(TIME_EVENT);

typedef enum {
    TIME_EVENT_SYNCED = 1,
    TIME_EVENT_TZ_CHANGED,
} time_event_id_t;

/* Apply stored POSIX TZ via setenv("TZ") + tzset(), initialize esp_netif_sntp (pool.ntp.org +
 * time.google.com, hourly resync), and register NET_EVENT_GOT_IP / SETTINGS_EVENT_TZ_CHANGED handlers.
 * Non-blocking; 0 NVS writes. Call after settings_load() and esp_event_loop_create_default(). */
esp_err_t time_sync_start(void);

/* True when wall-clock time(NULL) > TIME_SYNC_VALID_EPOCH (1700000000). Thread-safe. */
bool time_sync_is_valid(void);

/* Persist and immediately apply a new POSIX TZ string (convenience wrapper over settings_set_tz()). */
esp_err_t time_sync_set_tz(const char *tz);

#ifdef __cplusplus
}
#endif
```

## 4. `components/brew_timer/include/brew_timer.h` (Additions)

```c
/* Register TIME_EVENT_SYNCED handler to resume a persisted synced brew after power loss (FR-14).
 * Call once during app_main() after settings_load() and time_sync_start(). Non-blocking. */
void brew_timer_init(void);

/* Effective wall-clock Unix epoch when the active brew started, or 0 when idle or clock unsynced.
 * If a brew started unsynced and the clock later synced, derives (now - elapsed) for display only (0 NVS writes). */
int64_t brew_timer_start_epoch(void);
```

## 5. `components/ui/ui_strings.h` / `.c` (Additions)

| Symbol | Values | Notes |
|---|---|---|
| `ui_str_weekday[7]` | `"Pazar"`, `"Pazartesi"`, `"Salı"`, `"Çarşamba"`, `"Perşembe"`, `"Cuma"`, `"Cumartesi"` | Indexed by `tm.tm_wday` (`0..6`) |
| `ui_str_month[12]` | `"Ocak"`, `"Şubat"`, `"Mart"`, `"Nisan"`, `"Mayıs"`, `"Haziran"`, `"Temmuz"`, `"Ağustos"`, `"Eylül"`, `"Ekim"`, `"Kasım"`, `"Aralık"` | Indexed by `tm.tm_mon` (`0..11`) |
| `UI_STR_DATE_FMT` | `"%d %s %d"` | `day`, `month_name`, `year` (e.g. `"27 Kasım 2026"`) |
| `UI_STR_CLOCK_HM_FMT` | `"%02d:%02d"` | Header `HH:MM` and stage list `HH:MM` |
| `UI_STR_CLOCK_SEC_FMT` | `":%02d"` | Header small seconds in `font_dmmono_16` |
