/*
 * Brew session on the monotonic clock (no LVGL, no NVS).
 * Contract: specs/004-main-screen/contracts/ui-api.md. Thread-safe, non-blocking.
 */
#pragma once

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Start a brew from zero. No-op if a brew is already running. */
void brew_timer_start(void);

/* Stop the brew and return to idle. No-op if idle. */
void brew_timer_reset(void);

bool brew_timer_running(void);

/* Seconds since start; 0 when idle; clamped to UINT32_MAX. */
uint32_t brew_timer_elapsed_s(void);

/* Returns true once if the active brew was resumed after a reboot (clears the flag atomically).
 * Always false until slice 07 wires brew resume. Used by ui_alerts to suppress alerts on resume (FR-32). */
bool brew_timer_take_resumed(void);

#ifdef __cplusplus
}
#endif
