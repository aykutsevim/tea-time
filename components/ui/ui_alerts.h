/*
 * Sound and visual alert controller (FR-29..FR-34, docs/design/ui-spec.md §5a).
 * Contract: specs/006-sound-alerts/contracts/alerts-api.md §5.
 * All functions MUST be called from the LVGL task (or under board_lvgl_lock()).
 */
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
