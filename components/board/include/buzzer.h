/*
 * Non-blocking external buzzer driver on GPIO6 (Sensor AD header, docs/hardware/hardware.md §2a).
 * Contract: specs/006-sound-alerts/contracts/alerts-api.md §2.
 * No LVGL dependency; safe to call from any task.
 */
#pragma once

#include <stddef.h>
#include <stdint.h>
#include "esp_err.h"

#ifdef __cplusplus
extern "C" {
#endif

#define BUZZER_MAX_NOTES 8

typedef struct {
    uint32_t freq_hz; /* Passive piezo tone frequency in Hz (ignored in active mode) */
    uint16_t on_ms;   /* Tone-on duration in ms (0 = silence only) */
    uint16_t off_ms;  /* Silence gap after tone in ms */
} buzzer_note_t;

/* Configure LEDC (passive mode) or GPIO (active mode) on CONFIG_TEA_BUZZER_GPIO and create
 * the esp_timer one-shot handle. Output starts silent. No-op (returns ESP_OK) if GPIO < 0. */
esp_err_t buzzer_init(void);

/* Start playing pattern[0..n-1] repeated `repeat` times asynchronously via esp_timer.
 * Copies the pattern internally (n clamped to BUZZER_MAX_NOTES). Any active pattern is stopped
 * and replaced immediately. No-op if pattern == NULL, n == 0, repeat == 0, or not initialized. */
void buzzer_play(const buzzer_note_t *pattern, size_t n, uint8_t repeat);

/* Immediately silence the output and cancel any pending esp_timer step. Safe if already idle. */
void buzzer_stop(void);

#ifdef __cplusplus
}
#endif
