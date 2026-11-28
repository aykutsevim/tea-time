/*
 * Persistent device settings (NVS namespace "teatimer", no LVGL).
 * Contract: specs/005-settings-overlay/contracts/settings-api.md
 * Schema:   docs/design/technical-spec.md §4.3
 */
#pragma once

#include <stdbool.h>
#include "esp_err.h"
#include "esp_event.h"
#include "brew_model.h"

#ifdef __cplusplus
extern "C" {
#endif

#define SETTINGS_CFG_VER     1u
#define SETTINGS_TZ_MAX_LEN  65u       /* max 64 POSIX TZ chars + NUL */
#define SETTINGS_TZ_DEFAULT  "<+03>-3" /* Europe/Istanbul (UTC+3, no DST, FR-17) */

ESP_EVENT_DECLARE_BASE(SETTINGS_EVENT);

typedef enum {
    SETTINGS_EVENT_THRESHOLDS_CHANGED = 1,
    SETTINGS_EVENT_SOUND_CHANGED,
    SETTINGS_EVENT_QUIET_CHANGED,
    SETTINGS_EVENT_TZ_CHANGED,
} settings_event_id_t;

typedef struct {
    bool enabled;
    uint16_t from_min; /* 0..1439 (minutes after midnight) */
    uint16_t to_min;   /* 0..1439 */
} settings_quiet_hours_t;

/* Initialize mutex and load persisted values from NVS (read-only).
 * Must be called once after nvs_flash_init() and esp_event_loop_create_default(), before UI/tasks.
 * Missing, corrupt, or version-mismatched data loads defaults cleanly with ZERO NVS writes. */
esp_err_t settings_load(void);

/* Copy active thresholds into *out. Thread-safe. No-op if out == NULL. */
void settings_get_thresholds(brew_thresholds_t *out);

/* Validate via brew_thresholds_valid(t), atomically write cfg_ver + 4 keys + nvs_commit(),
 * log the write, update memory, and post SETTINGS_EVENT_THRESHOLDS_CHANGED.
 * Returns ESP_ERR_INVALID_ARG (without writing) if t == NULL or invalid. */
esp_err_t settings_set_thresholds(const brew_thresholds_t *t);

/* Restore BREW_THRESHOLDS_DEFAULT (25/40/120/180 min) via settings_set_thresholds().
 * Does not modify the sound-alert preference. */
esp_err_t settings_reset_thresholds(void);

/* Return active sound-alert enabled preference (default: true). Thread-safe. */
bool settings_get_sound(void);

/* Write cfg_ver + snd_en + nvs_commit(), log the write, update memory,
 * and post SETTINGS_EVENT_SOUND_CHANGED. */
esp_err_t settings_set_sound(bool enabled);

/* Copy active quiet-hours config into *out (default: enabled=false). Thread-safe. */
void settings_get_quiet_hours(settings_quiet_hours_t *out);

/* Persist quiet_from/quiet_to (when enabled) or erase them (when !enabled), commit atomically,
 * log the NVS write, update memory under mutex, and post SETTINGS_EVENT_QUIET_CHANGED outside mutex.
 * Returns ESP_ERR_INVALID_ARG if q == NULL, or if q->enabled and (from>=1440 || to>=1440 || from==to). */
esp_err_t settings_set_quiet_hours(const settings_quiet_hours_t *q);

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

#ifdef __cplusplus
}
#endif
