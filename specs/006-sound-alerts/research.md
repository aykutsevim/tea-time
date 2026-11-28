# Phase 0 Research: Sound and Visual Alerts (Slice 05)

All technical decisions for Slice 05 (`sound-alerts`) were resolved against the existing codebase (`components/board/`, `components/brew_model/`, `components/settings/`, `components/ui/`, `main/main.c`) and project design docs (`docs/design/technical-spec.md §4.4a`, `docs/hardware/hardware.md §2a`, `docs/design/ui-spec.md §5 & §5a`).

---

## R1 — Buzzer driver placement, LEDC vs GPIO modes, and non-blocking timing

- **Decision**: Implement `components/board/buzzer.c` and `components/board/include/buzzer.h` as a standalone driver initialized from `main/main.c` right after `board_init()`, leaving `board_lcd.c`, `board_exio.c`, and `lvgl_port.c` completely untouched (Constitution IV). Add a `menu "Buzzer"` in `components/board/Kconfig` with `CONFIG_TEA_BUZZER_GPIO` (default `6`, `-1` to disable), `CONFIG_TEA_BUZZER_ACTIVE` (default `n`), and `CONFIG_TEA_BUZZER_ACTIVE_LOW` (default `n`).
  - **Passive mode (`!CONFIG_TEA_BUZZER_ACTIVE`)**: Use `LEDC_LOW_SPEED_MODE`, `LEDC_TIMER_0`, `LEDC_CHANNEL_0`, `LEDC_TIMER_8_BIT`, duty `128` (50 %) while sounding, and `ledc_stop(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_0, idle_level)` while silent (zero residual PWM buzz). Apply `.flags.output_invert = CONFIG_TEA_BUZZER_ACTIVE_LOW ? 1 : 0`. Update timer frequency with `ledc_set_freq()` when `note.freq_hz` changes.
  - **Active mode (`CONFIG_TEA_BUZZER_ACTIVE`)**: Configure GPIO output once in `buzzer_init()`, drive `!idle_level` when sounding and `idle_level` when silent.
  - **Non-blocking playback**: Run a single `esp_timer` one-shot handle (`ESP_TIMER_TASK` dispatch) stepping through a copy of the pattern (`BUZZER_MAX_NOTES = 8`, `on` phase → `off` phase → next note → next repeat). Guard state with a statically allocated FreeRTOS mutex (`StaticSemaphore_t`) so `buzzer_play()` / `buzzer_stop()` are safe from the LVGL task or any other task (e.g., slice 08 HTTP handler) and complete in microseconds.
- **Rationale**:
  - `components/board/CMakeLists.txt` already has `PRIV_REQUIRES driver esp_timer`, so zero new external dependencies are needed.
  - Representing the FRESH 10-second repeat cycle directly as `{ {2700, 150, 150}, {2700, 150, 150}, {2700, 150, 9250} }` with `repeat = 6` (`150+150+150+150+150+9250 = 10000 ms`, `6 × 10 s = 60 s`) satisfies `FR-29` using the exact `buzzer_play(pattern, n, repeat)` API from `technical-spec §4.4a` with a single `esp_timer` and exact 10 s / 60 s timing!
  - `buzzer_stop()` cancels the `esp_timer` and immediately drives the output to idle level — silencing even mid-tone (`800 ms` SPOILED beep or mid-burst FRESH) instantaneously.
- **Alternatives considered**:
  - Calling `buzzer_init()` inside `board_lcd.c`: avoided to keep legacy bring-up files untouched (Constitution IV).
  - Running a dedicated FreeRTOS task with `vTaskDelay()` for buzzer patterns: wastes ~2–3 KB task stack RAM and makes mid-tone interruption more complex than an `esp_timer` one-shot chain.

---

## R2 — Pure quiet-hours evaluation in `brew_model` (TDD)

- **Decision**: Add `bool brew_quiet_hours_active(bool enabled, uint16_t from_min, uint16_t to_min, uint16_t now_min)` to `components/brew_model/include/brew_model.h` and `brew_model.c`, following strict TDD (write `components/brew_model/test/test_quiet.c` first, verify fail, then implement and pass).
  - Returns `false` if `!enabled`, `from_min >= 1440u`, `to_min >= 1440u`, `now_min >= 1440u`, or `from_min == to_min`.
  - If `from_min < to_min` (daytime): `now_min >= from_min && now_min < to_min`.
  - If `from_min > to_min` (overnight wrap-around, e.g. 23:00–07:00): `now_min >= from_min || now_min < to_min`.
- **Rationale**:
  - Matches Constitution II (all core decision logic pure C11 and host-tested) and directly verifies SC-007 (100 % boundary coverage) without needing SNTP or waiting for wall-clock time on the board.
  - `ui_alerts.c` checks `time(NULL) > 1700000000` (exact clock-valid rule from `technical-spec §4.4`), converts `localtime_r(&now, &lt)` to `lt.tm_hour * 60 + lt.tm_min`, and calls `brew_quiet_hours_active()`. Before slice 07 SNTP lands, `time(NULL)` is near epoch 0 so quiet hours stay inactive automatically.
- **Alternatives considered**:
  - Inlining quiet-hours arithmetic inside `ui_alerts.c`: untestable on the host and violates Constitution II's pure-logic discipline.

---

## R3 — Toast click consumption and layering over the settings overlay

- **Decision**: Create the `"Çay hazır!"` toast on `lv_layer_top()` as a full-screen `800×480` transparent clickable click catcher (`s_toast_catcher`, `LV_OBJ_FLAG_CLICKABLE`, non-scrollable, no `LV_OBJ_FLAG_EVENT_BUBBLE`) containing a non-clickable `800×120` centred banner (`bg = ui_theme_state(BREW_FRESH)->bar` `#F07F3C`, text `UI_STR_TOAST_READY` `"Çay hazır!"` in `font_dmsans_31b`, colour `UI_COLOR_BG` `#15110E`).
  - On `LV_EVENT_PRESSED` of `s_toast_catcher`: immediately call `buzzer_stop()` (sub-50 ms silence on touch-down!).
  - On `LV_EVENT_RELEASED` (and `LV_EVENT_PRESS_LOST`) of `s_toast_catcher`: delete `s_toast_catcher` and its 60,000 ms one-shot `lv_timer` (`s_toast_timer`).
- **Rationale**:
  - Keeping `s_toast_catcher` alive until finger release (`LV_EVENT_RELEASED`) guarantees LVGL's input device state machine consumes the entire press-and-release gesture on the catcher so ZERO touch events can ever pass through to **Sıfırla**, header icons, or an open settings overlay underneath (FR-002, AC-31).
  - Creating `s_toast_catcher` on `lv_layer_top()` places it above both the main screen and any open settings overlay (`s_backdrop`), so if FRESH occurs while editing settings, tapping dismisses ONLY the toast and preserves the user's open overlay!
  - Auto-dismiss uses a 60,000 ms `lv_timer` running on the LVGL task (Constitution III — zero cross-task LVGL calls), deleted cleanly if dismissed early or on `ui_alerts_stop()`.
- **Alternatives considered**:
  - Deleting `s_toast_catcher` inside `LV_EVENT_PRESSED`: risk of releasing onto an underlying widget if LVGL re-targets on release; split press (`buzzer_stop`) + release (delete toast) gives instant silence AND 100 % touch isolation.
  - Using `LV_EVENT_CLICKED` instead of `LV_EVENT_RELEASED`: a slight finger slide during an absent-minded tap might cancel `CLICKED` and fail to dismiss the toast; `RELEASED` always dismisses reliably.

---

## R4 — Transition detection, suppression, and `SETTINGS_EVENT` split in `ui_main.c`

- **Decision**: Split `ui_main.c`'s single `s_settings_dirty` flag into two atomic flags: `s_thresholds_dirty` (set on `SETTINGS_EVENT_THRESHOLDS_CHANGED`) and `s_sound_dirty` (set on `SETTINGS_EVENT_SOUND_CHANGED`).
  - In `refresh_timer_cb()`:
    - When `atomic_exchange(&s_thresholds_dirty, false)`: reload `s_thr`, log, and force `ui_refresh(true)`.
    - When `atomic_exchange(&s_sound_dirty, false)`: read `bool snd = settings_get_sound()`, update the header speaker icon via `apply_sound_icon(snd)`, and call `ui_alerts_on_sound_changed(snd)` (immediately silences active repeating FRESH beeps if muted!).
  - In `ui_refresh()` (live mode `#if CONFIG_TEA_UI_FORCE_STATE == 0`): pass `state` to `ui_alerts_on_state(state)`.
  - `ui_alerts_on_state(state)` uses `s_initialized` (suppresses boot/first evaluation), `brew_timer_take_resumed()` (suppresses slice 07 brew resume), and `brew_alert_state(s_prev_state, state)` (from `brew_model`, returns `now` only on forward transitions and returns only the final state on multi-stage jumps!).
  - Leaving `BREW_FRESH` (whether advancing to `PERFECT`/`SPOILED`, moving backward to `BREWING`, or resetting to `IDLE`) dismisses any active `"Çay hazır!"` toast and stops any repeating FRESH buzzer before evaluating the new state's alert.
- **Rationale**:
  - Splitting `s_thresholds_dirty` and `s_sound_dirty` avoids forcing a full threshold/stage-list redraw when toggling sound, while keeping the header icon and overlay switch synchronized within ≤250 ms via the exact Constitution III atomic-flag pattern!
  - Reusing `brew_alert_state()` from slice 02 (`components/brew_model`) ensures zero duplicated transition rules (Constitution II).
- **Alternatives considered**:
  - Updating `ui_main.c`'s header icon directly from `ui_settings_overlay.c`: breaks decoupling when slice 08 toggles sound via `POST /api/config`. Routing through `SETTINGS_EVENT_SOUND_CHANGED` → `s_sound_dirty` handles header tap, overlay Kaydet, AND future web API identically!

---

## R5 — Quiet-hours persistence in `components/settings/`

- **Decision**: Extend `components/settings/` with `settings_quiet_hours_t { bool enabled; uint16_t from_min; uint16_t to_min; }`, `settings_get_quiet_hours()`, `settings_set_quiet_hours()`, and `SETTINGS_EVENT_QUIET_CHANGED`, storing `quiet_from` and `quiet_to` (`u16`) in NVS namespace `"teatimer"` per `docs/design/technical-spec.md §4.3`.
  - On `settings_load()` (`NVS_READONLY`, 0 writes): read `quiet_from` and `quiet_to` independently under `cfg_ver == 1`. Both absent → `enabled = false` (default off). Both present and `< 1440` and `from != to` → `enabled = true`. Partial/corrupt → log warning, keep `enabled = false`.
  - On `settings_set_quiet_hours()`: validate (`!enabled` OR valid distinct `0..1439`), write or erase keys + `cfg_ver` + single `nvs_commit()`, log `NVS write quiet_hours: ...`, update under mutex, post `SETTINGS_EVENT_QUIET_CHANGED` outside mutex.
- **Rationale**: Matches the NVS schema reserved in slice 04 (`docs/design/technical-spec.md §4.3`) with zero schema migration and zero boot writes (NFR-3, AC-29).
- **Alternatives considered**: Hard-coding quiet hours off in slice 05 and deferring persistence to slice 08: rejected because `docs/slices/05-sound-alerts.md` explicitly assigns FR-34 storage keys `quiet_from`/`quiet_to` and runtime logic to slice 05.

---

## R6 — Fonts, icons, and Turkish glyphs (zero font regeneration needed)

- **Decision**: Reuse existing committed fonts and glyphs — zero font regeneration required:
  - Toast text `"Çay hazır!"` (plain text without emoji per `ui-spec §5a`) uses `font_dmsans_31b` (`Ç` `0xC7` and `ı` `0x131` verified in `components/ui/fonts/README.md`).
  - Header speaker icons use `font_icons_20`: `LV_SYMBOL_VOLUME_MAX` (`0xF028`, `UI_COLOR_TEXT_SECONDARY`) when sound is on; `LV_SYMBOL_MUTE` (`0xF026`, `UI_COLOR_MUTED`) when muted (`ui-spec §5a`).
  - Overlay `"Test"` button uses `font_dmsans_17sb` (ASCII).
- **Rationale**: Every required glyph is already compiled in flash (`components/ui/fonts/README.md`), avoiding any flash growth or font-tooling churn.

---

## R7 — Overlay sound-row layout with the Test button

- **Decision**: In `components/ui/ui_settings_overlay.c`'s existing `48 px` sound row (`478 px` wide inside the `520×360` card), place:
  - `"Sesli uyarı"` (`font_dmsans_15`, `flex_grow = 1`)
  - `lv_switch` (`56×30`, `ext_click_area = 10` → `76×50` touch target)
  - `18 px` column gap (`pad_column = 18` — exceeds the switch's `10 px` right extended click area so touch areas never overlap!)
  - `"Test"` button (`80×48`, `ui_style_btn_outline`, `font_dmsans_17sb`, calling `ui_alerts_play_test()`).
- **Rationale**: Preserves the exact `520×360` modal card geometry (`340 px` inside `342 px` vertical content box), gives both the switch (`76×50`) and **Test** button (`80×48`) genuine `≥48×48` touch targets (`ui-spec §6`) with `8 px` dead-zone separation between their hit boxes, and matches `docs/design/ui-spec.md §5`.
