# Slice 04 — Settings persistence and on-device overlay (M4a)

**Feature short name:** `settings-overlay` · **Depends on:** 03
**Goal:** brew intervals (and the sound on/off flag) stored in NVS, editable from a gear-button overlay on the main screen, applied live to a running brew.
**Requirements:** FR-4, FR-5, FR-6, FR-7, FR-8 (on-device part), FR-31 (storage only), NFR-3; AC-9, AC-10 (device part), AC-11, AC-12 (device part), AC-29.

## `/speckit-specify` prompt

```text
Feature: configurable brew intervals on the device.

Why: the 25/40/120/180-minute stage times are a guess (docs/product/decisions.md Q7). Each office brews differently, so people must be able to change them on the device, and the values must survive power cuts.

Stories:
- P1 — I tap the gear icon, an overlay "Demleme Süreleri" opens with four rows (Taze, Tam dem, Fazla demli, Zift), each with − / + buttons in 1-minute steps (long press repeats, 5-minute steps after 2 s). Kaydet saves, İptal discards (FR-8, docs/design/ui-spec.md §5).
- P1 — If the values are not strictly increasing or out of range, Kaydet is disabled and a red error line explains why; nothing partial is saved (FR-5, AC-10).
- P1 — Saved values survive reboot and power loss; the stage list (offsets "+N dk") shows the new values (FR-6, AC-9).
- P1 — Changing values while a brew runs re-evaluates the state within 1 s without restarting the timer (FR-7, AC-11).
- P2 — Varsayılan restores 25/40/120/180 (FR-6, AC-12).
- P2 — The overlay also has the "Sesli uyarı" on/off switch (stored now; sound itself comes in the next feature) and a Test button that is hidden until sound exists.

Rules: storage is written only when the user presses Kaydet/Varsayılan, never periodically (NFR-3, AC-29). Out of scope: web editing, sound playback, time zone.
```

## `/speckit-plan` prompt

```text
Implementation plan for settings-overlay:

- components/settings/: NVS namespace "teatimer", schema in docs/design/technical-spec.md §4.3 (cfg_ver, t_fresh, t_perfect, t_over, t_spoiled, snd_en; tz/quiet/brew_start keys reserved for later slices). API per §4.3: settings_load(), settings_get_thresholds(), settings_set_thresholds() (validate with brew_thresholds_valid, write all four + one nvs_commit), settings_reset_thresholds(), settings_get_sound()/settings_set_sound(). Thread-safe with a mutex; getters return copies. Log every NVS write (AC-29). On missing/corrupt/older cfg_ver: load defaults, do not write until the user saves.
- Change notification: esp_event base SETTINGS_EVENT (SETTINGS_EVENT_THRESHOLDS_CHANGED, SETTINGS_EVENT_SOUND_CHANGED). The UI handler only sets an atomic dirty flag; the 250 ms UI lv_timer reads settings and refreshes (constitution III). brew_timer keeps its start time; state is recomputed from existing elapsed (FR-7).
- components/ui/ui_settings_overlay.c: modal on lv_layer_top(): backdrop 50 % black, card 520×360 radius 14 (docs/design/ui-spec.md §7), rows with lv_btn −/+ using LV_EVENT_LONG_PRESSED_REPEAT (step 5 after 2 s), working copy in a local brew_thresholds_t, live validation enabling/disabling Kaydet, error text from ui_strings.c, lv_switch for sound. Gear icon callback in ui_main opens it.
- main.c init order per docs/design/technical-spec.md §5: settings_load before board/UI.
- Testing: host tests unchanged; device quickstart covers AC-9 (reboot persistence), AC-10, AC-11 (FRESH, lower t_perfect below elapsed → PERFECT within 1 s), AC-12, AC-29 (log shows no writes while idle/brewing).
```

## Done when
- AC-9, AC-10 (device), AC-11, AC-12 (device), AC-29 pass on the board.
