# Slice 05 — Sound alerts (M4b)

**Feature short name:** `sound-alerts` · **Depends on:** 04 · **Hardware:** 3.3 V passive buzzer module on the HY2.0 "Sensor AD" header (GPIO6), see `docs/hardware/hardware.md §2a`
**Requirements:** FR-29 … FR-33, FR-34 (logic; active once the clock exists in 07); AC-31 … AC-36 (AC-35 web part in 08).

## `/speckit-specify` prompt

```text
Feature: sound and visual alerts when the tea reaches key stages.

Why: people don't watch the screen; they need to hear when tea is ready. The board has no speaker, so an external buzzer is plugged into the sensor header (docs/product/functional-spec.md §7a).

Stories:
- P1 — When the brew enters FRESH, the buzzer plays 3 short beeps, repeated every 10 s, and a large "Çay hazır!" toast covers the middle of the screen. One touch anywhere stops both (the touch does not press anything underneath). Without a touch it stops after 1 minute and the screen stays in FRESH (FR-29, FR-30, AC-31).
- P1 — PERFECT plays 2 short beeps once; SPOILED plays one long beep once (AC-32).
- P1 — Sıfırla stops any sound.
- P2 — I can mute sound from the header speaker icon or the settings overlay; muted shows a mute icon, the toast still appears, and the setting survives reboot (FR-31, AC-33).
- P2 — No sound on boot, on brew resume after reboot, and when a settings change skips several states only the final state's pattern plays (FR-32, AC-34).
- P2 — With no buzzer connected everything works and nothing errors (FR-33, AC-35). A Test button in the overlay plays the FRESH pattern once.
- P3 — Optional quiet hours (e.g. 23:00–07:00) make alerts visual-only, only when the clock is synced; default off (FR-34).

Beeping never stalls the screen (AC-36). Patterns: docs/product/functional-spec.md §7a table. Toast: docs/design/ui-spec.md §5a.
```

## `/speckit-plan` prompt

```text
Implementation plan for sound-alerts:

- components/board/buzzer.c/.h per docs/design/technical-spec.md §4.4a: LEDC timer 0 / channel 0, 8-bit duty, ~2.7 kHz 50 % for passive; Kconfig CONFIG_TEA_BUZZER_GPIO (6), CONFIG_TEA_BUZZER_ACTIVE, CONFIG_TEA_BUZZER_ACTIVE_LOW. API buzzer_init(), buzzer_play(const buzzer_note_t*, size_t n, uint8_t repeat), buzzer_stop(). Non-blocking esp_timer one-shot chain; safe to call from the LVGL task.
- components/ui/ui_alerts.c: pattern definitions (FRESH 3×150/150 repeating every 10 s for max 60 s; PERFECT 2× short; SPOILED 1×800 ms). Transition detection in the UI refresh timer using brew_alert_state_for_transition(prev, now) from brew_model; suppress on boot/first evaluation and on resume (flag set by brew_timer resume path, wired in slice 07). Respect settings_get_sound() and quiet hours (settings keys quiet_from/quiet_to; check only when time(NULL) > 1700000000).
- Toast: full-width 120 px object on lv_layer_top() with a transparent full-screen click catcher behind it (LV_OBJ_FLAG_CLICKABLE, consumes the event); colour = FRESH `bar` per docs/design/ui-spec.md §5a; dismiss → buzzer_stop(); auto-hide after 60 s.
- Header mute icon toggles settings_set_sound() (NVS write on user action only); overlay switch + Test button enabled.
- Testing: device quickstart for AC-31…AC-36 with fast thresholds, with and without the buzzer connected; measure UI timer cost while beeping.
```

## Done when
- AC-31 … AC-34, AC-36 and AC-35 (device part) pass on the board.
