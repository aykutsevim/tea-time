# Contracts: Sound and Visual Alerts (Slice 05)

## 1. Pure Quiet-Hours Helper (`components/brew_model/include/brew_model.h`)

Pure C11, stateless, no platform headers (Constitution II).

```c
/* Returns true if local time now_min (0..1439) falls within quiet hours [from_min, to_min).
 * Supports overnight wrap-around (from_min > to_min, e.g. 23:00..07:00).
 * Returns false if !enabled, from_min == to_min, or any minute >= 1440. */
bool brew_quiet_hours_active(bool enabled, uint16_t from_min, uint16_t to_min, uint16_t now_min);
```

## 2. Board Buzzer Driver (`components/board/include/buzzer.h`)

Non-blocking external buzzer driver (`docs/design/technical-spec.md §4.4a`, `docs/hardware/hardware.md §2a`). No LVGL dependency; safe to call from any task.

```c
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
```

### Buzzer Contract Rules (`B1`–`B5`)

- **B1 (Non-blocking)**: `buzzer_play()` and `buzzer_stop()` MUST return immediately without delays or waits (`NFR-1`, `AC-36`).
- **B2 (Clean idle level)**: Before first play, between notes, after completion, and after `buzzer_stop()`, the pin MUST sit cleanly at the configured idle level (`ledc_stop` in passive mode, idle GPIO level in active mode).
- **B3 (Preemption)**: Calling `buzzer_play()` while a pattern is active MUST stop the prior timer and start the new pattern cleanly with no overlapping callbacks; the `esp_timer` callback MUST guard against stale wakeups under `s_mutex` via `if (!s_active || esp_timer_is_active(s_timer)) return;`.
- **B4 (Absent hardware & silent notes)**: Operating with nothing connected to `CONFIG_TEA_BUZZER_GPIO` MUST produce zero errors (`FR-33`, `AC-35`); notes with `on_ms == 0` or passive `freq_hz == 0` MUST keep output silent without calling `ledc_set_freq(0)`.
- **B5 (Thread safety)**: Internal state MUST be guarded so calls from the LVGL task, `esp_timer` callback, or future HTTP task (`slice 08`) never race.

## 3. Settings Quiet-Hours Extension (`components/settings/include/settings.h`)

```c
typedef enum {
    SETTINGS_EVENT_THRESHOLDS_CHANGED = 1,
    SETTINGS_EVENT_SOUND_CHANGED,
    SETTINGS_EVENT_QUIET_CHANGED,
} settings_event_id_t;

typedef struct {
    bool enabled;
    uint16_t from_min; /* 0..1439 (minutes after midnight) */
    uint16_t to_min;   /* 0..1439 */
} settings_quiet_hours_t;

/* Copy active quiet-hours config into *out (default: enabled=false). Thread-safe. */
void settings_get_quiet_hours(settings_quiet_hours_t *out);

/* Persist quiet_from/quiet_to (when enabled) or erase them (when !enabled), commit atomically,
 * log the NVS write, update memory under mutex, and post SETTINGS_EVENT_QUIET_CHANGED outside mutex.
 * Returns ESP_ERR_INVALID_ARG if q == NULL, or if q->enabled and (from>=1440 || to>=1440 || from==to). */
esp_err_t settings_set_quiet_hours(const settings_quiet_hours_t *q);
```

## 4. Brew Timer Resume Hook (`components/brew_timer/include/brew_timer.h`)

```c
/* Returns true once if the active brew was resumed after a reboot (clears the flag atomically).
 * Always false until slice 07 wires brew resume. Used by ui_alerts to suppress alerts on resume (FR-32). */
bool brew_timer_take_resumed(void);
```

## 5. Private UI Alerts Interface (`components/ui/ui_alerts.h`)

All functions MUST be called from the LVGL task (or under `board_lvgl_lock()`).

```c
#pragma once

#include <stdbool.h>
#include "brew_model.h"

/* Notify alert engine of the current brew state from ui_refresh().
 * Suppresses first call (boot), resumed brews, backward changes, and skipped intermediate stages. */
void ui_alerts_on_state(brew_state_t state);

/* Immediately stop any active buzzer pattern and dismiss any active "Çay hazır!" toast (Sıfırla). */
void ui_alerts_stop(void);

/* React to a change in settings_get_sound(): if disabled, silence buzzer immediately while keeping
 * any visible toast intact (FR-31). */
void ui_alerts_on_sound_changed(bool enabled);

/* Play the FRESH 3-short-beep pattern once for hardware wiring check (overlay Test button).
 * No toast; plays regardless of mute or quiet-hours state; zero NVS writes. */
void ui_alerts_play_test(void);
```

## 6. UI String Table Additions (`components/ui/ui_strings.h` / `ui_strings.c`)

| Symbol | Value (UTF-8) | Font | Verified Glyphs |
|---|---|---|---|
| `UI_STR_TOAST_READY` | `"Çay hazır!"` | `font_dmsans_31b` | ASCII + `Ç` (`0xC7`), `ı` (`0x131`); plain text without emoji (`ui-spec §5a`) |
| `UI_STR_SETTINGS_BTN_TEST` | `"Test"` | `font_dmsans_17sb` | ASCII |

## 7. Application Init Order (`main/main.c`)

```text
settings_load()
board_init()
buzzer_init()             <-- NEW (after board_init, before ui_main_create)
board_lvgl_lock(-1)
  ui_main_create()        <-- initializes header speaker icon from settings_get_sound()
board_lvgl_unlock()
```
