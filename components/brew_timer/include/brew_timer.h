/*
 * Brew session on the monotonic clock with synced wall-clock persistence & resume (no LVGL).
 * Contracts: specs/004-main-screen/contracts/ui-api.md, specs/008-time-sync/contracts/time-resume-api.md.
 * Thread-safe, non-blocking.
 */
#pragma once

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Register TIME_EVENT_SYNCED handler to resume a persisted synced brew after power loss (FR-14).
 * Call once during app_main() after settings_load() and time_sync_start(). Non-blocking. */
void brew_timer_init(void);

/* Start a brew from zero. No-op if a brew is already running.
 * Persists brew_start to NVS once if the wall clock is valid; writes nothing if unsynced. */
void brew_timer_start(void);

/* Stop the brew and return to idle. No-op if idle.
 * Erases any persisted brew_start from NVS (0 writes if none stored). */
void brew_timer_reset(void);

bool brew_timer_running(void);

/* Seconds since start; 0 when idle; clamped to UINT32_MAX. */
uint32_t brew_timer_elapsed_s(void);

/* Effective wall-clock Unix epoch when the active brew started, or 0 when idle or clock unsynced.
 * If a brew started unsynced and the clock later synced, derives (now - elapsed) for display only (0 NVS writes). */
int64_t brew_timer_start_epoch(void);

/* Returns true once if the active brew was resumed after a reboot (clears the flag atomically).
 * Used by ui_alerts to suppress transition alerts on resume (FR-32). */
bool brew_timer_take_resumed(void);

#ifdef __cplusplus
}
#endif
