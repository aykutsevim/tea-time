# Phase 0 Research: Settings Persistence and On-Device Overlay (Slice 04)

All technical unknowns from the slice 04 specification and plan prompt were resolved against the existing codebase (`main/`, `components/ui/`, `components/brew_model/`, `components/brew_timer/`, `partitions.csv`) and project specifications (`docs/design/technical-spec.md`, `docs/design/ui-spec.md`).

---

## R1 — NVS partition, read-only load, and partial-key resilience

- **Decision**: Use the default `nvs` partition initialized by `nvs_flash_init()` in `main/main.c`, with namespace `"teatimer"`. In `settings_load()`, open `"teatimer"` with `NVS_READONLY` only. Treat `ESP_ERR_NVS_NOT_FOUND` (fresh flash), missing/mismatched `cfg_ver != 1`, or invalid threshold sets as non-fatal fallbacks to defaults (`BREW_THRESHOLDS_DEFAULT`, `snd_en = true`) without performing any NVS write. Read the four thresholds as an all-or-nothing group and read `snd_en` independently under `cfg_ver == 1`.
- **Rationale**:
  - Satisfies NFR-3 and AC-29 strictly: opening `NVS_READONLY` makes accidental writes during boot impossible even when the namespace does not exist yet.
  - Reading thresholds and `snd_en` independently under `cfg_ver == 1` handles the valid scenario where a user on a fresh device toggles only **Sesli uyarı** and presses **Kaydet** (writing `cfg_ver` and `snd_en` without having modified thresholds), ensuring both `snd_en` and the default thresholds load properly on the next boot.
  - Reuses the existing `nvs` partition (24 KB in `partitions.csv`) already initialized in `main/main.c` rather than adding a second `nvs_flash_init_partition("storage")` step; `storage` remains free for future non-default data if needed.
- **Alternatives considered**:
  - Opening `"teatimer"` with `NVS_READWRITE` in `settings_load()` to pre-populate defaults on first boot: rejected because it writes NVS on boot (violates Constitution V / NFR-3 / AC-29).
  - Storing thresholds as a single NVS blob: rejected because `docs/design/technical-spec.md §4.3` specifies individual `u32` keys (`t_fresh`, `t_perfect`, `t_over`, `t_spoiled`) plus `cfg_ver` (`u8`) and `snd_en` (`u8`).

---

## R2 — NVS write minimization and Kaydet / Varsayılan commit semantics

- **Decision**:
  - `settings_set_thresholds()` validates via `brew_thresholds_valid()`, writes `cfg_ver` + all 4 threshold keys, calls a single `nvs_commit()`, logs the write at `ESP_LOGI`, updates in-memory state under mutex, and posts `SETTINGS_EVENT_THRESHOLDS_CHANGED`.
  - `settings_set_sound()` writes `cfg_ver` + `snd_en`, calls a single `nvs_commit()`, logs the write at `ESP_LOGI`, updates in-memory state under mutex, and posts `SETTINGS_EVENT_SOUND_CHANGED`.
  - `settings_reset_thresholds()` delegates to `settings_set_thresholds(&BREW_THRESHOLDS_DEFAULT)` so it never alters `snd_en`.
  - In `ui_settings_overlay.c`, pressing **Kaydet** compares the working copy against current settings and writes only what changed (thresholds and/or sound), or closes cleanly with no flash write if neither changed. Pressing **Varsayılan** calls `settings_reset_thresholds()` and closes the overlay.
- **Rationale**:
  - Keeps flash wear minimal (NFR-3) while guaranteeing that every threshold change is atomic (all four keys in one commit) and every NVS write produces a clear diagnostic log line for AC-29 auditing.
  - Leaving `snd_en` untouched on **Varsayılan** matches `spec.md` FR-008 / AC-12 ("Varsayılan restores 25/40/120/180") without surprising users who muted sound.
- **Alternatives considered**:
  - Always writing all keys on **Kaydet** even when unchanged: unnecessary flash write wear; skipping no-op writes while still handling changed thresholds and/or changed sound cleanly satisfies both FR-006 and NFR-3.
  - Keeping the overlay open after **Varsayılan**: rejected in spec because it creates ambiguity if the user then taps **İptal** after storage was already written.

---

## R3 — Thread safety and UI notification (`SETTINGS_EVENT`)

- **Decision**: Guard `components/settings` in-memory state with a statically allocated FreeRTOS mutex (`xSemaphoreCreateMutexStatic()`). Acquire the mutex only while copying in-memory values (never across `esp_event_post()`). In `ui_main.c`, register an event handler on the default event loop for `SETTINGS_EVENT` (`ESP_EVENT_ANY_ID`) that ONLY executes `atomic_store(&s_settings_dirty, true)` (C11 `<stdatomic.h>`). In `refresh_timer_cb()` (250 ms `lv_timer` on the LVGL task), check `atomic_exchange(&s_settings_dirty, false)`; when true, fetch `settings_get_thresholds(&s_thr)` and call `ui_refresh(true)`.
- **Rationale**:
  - Strictly enforces Constitution III: zero `lv_*` calls and zero `board_lvgl_lock()` calls from the `esp_event` task, eliminating any possibility of AB/BA lock inversion between the LVGL lock, `settings` mutex, and event loop.
  - Calling `ui_refresh(true)` invalidates `s_cache`, forcing `apply_row_role()` to reformat all non-current `+N dk` stage list offsets AND forcing state/ring/marker/countdown re-evaluation against the new thresholds while leaving `brew_timer`'s monotonic start time intact (FR-7, AC-11).
  - Latency from `Kaydet`/`Varsayılan` to screen update is ≤ 250 ms (4× faster than the 1 s requirement in FR-006 / FR-010 / AC-11).
  - Reuses the exact same event path in slice 08 when the HTTP server updates settings from another task.
- **Alternatives considered**:
  - Having `ui_settings_overlay.c` call `ui_refresh(true)` directly: works for on-device edits, but breaks the architecture for slice 08 (web edits from HTTP task) and bypasses the event path required by `docs/design/technical-spec.md §4.3`. Routing all refreshes through `SETTINGS_EVENT` → `s_settings_dirty` → 250 ms `lv_timer` tests the real cross-task path in slice 04.

---

## R4 — Removal of `CONFIG_TEA_FAST_THRESHOLDS`

- **Decision**: Remove `CONFIG_TEA_FAST_THRESHOLDS` from `components/ui/Kconfig` and `components/ui/ui_main.c`. `s_thr` in `ui_main.c` becomes a mutable `static brew_thresholds_t s_thr` initialized from `settings_get_thresholds(&s_thr)` in `ui_main_create()`.
- **Rationale**:
  - `CONFIG_TEA_FAST_THRESHOLDS` was a slice 03 bridge before settings existed. With slice 04, users and testers set `1 / 2 / 3 / 4` minutes directly on the device (and persist them across reboots, as noted at the top of `docs/product/acceptance-criteria.md`).
  - Leaving a compile-time override would conflict with NVS settings and AC-9 / AC-12 (**Varsayılan** restoring `25/40/120/180`).
  - Debug Kconfig options `CONFIG_TEA_UI_FORCE_STATE`, `CONFIG_TEA_UI_ELAPSED_OFFSET_S`, `CONFIG_TEA_UI_GLYPH_TEST`, and `CONFIG_TEA_UI_PERF_LOG` stay intact and continue reading `s_thr` dynamically.
- **Alternatives considered**:
  - Making `CONFIG_TEA_FAST_THRESHOLDS` change the default thresholds when NVS is empty: rejected because it breaks AC-12 (`Varsayılan` must restore `25/40/120/180`) and adds a second set of defaults.

---

## R5 — Fonts and glyphs for overlay strings (zero font regeneration needed)

- **Decision**: Use only fonts already generated in `components/ui/fonts/` (`font_dmsans_17sb`, `font_dmsans_15`, `font_dmsans_14`, `font_dmmono_14`). Use ASCII `"-"` (`0x2D`) and `"+"` (`0x2B`) for spinner buttons (NOT Unicode minus `−` U+2212), and ASCII `"-"` in error ranges (NOT en-dash `–` U+2013).
- **Rationale**:
  - Verified against `components/ui/fonts/README.md`: all DM Sans fonts include `0x20-0x7E` plus Turkish glyphs (`Â Ç Ö Ü â ç ö ü Ğ ğ İ ı Ş ş`) and `—` (`0x2014`) / `→` (`0x2192`), while `font_icons_20` only has the 5 header/warning icons and does not contain FontAwesome plus/minus.
  - Unicode U+2212 (`−`) and U+2013 (`–`) are NOT in the generated glyph range and would render as missing-glyph boxes (violating AC-8). Using ASCII `"-"` and `"+"` in `font_dmsans_17sb` renders cleanly with zero missing glyphs and avoids modifying `tools/gen_fonts.mjs` or adding flash footprint.
- **Alternatives considered**:
  - Adding FontAwesome `LV_SYMBOL_MINUS` (`0xF068`) and `LV_SYMBOL_PLUS` (`0xF067`) to `font_icons_20`: unnecessary churn to `tools/gen_fonts.mjs` and generated font files when DM Sans 17 SemiBold already has clean `-` and `+` glyphs.

---

## R6 — Modal overlay layout math (`520×360` with ≥48×48 touch targets)

- **Decision**: Build the overlay on `lv_layer_top()` with a full-screen `800×480` clickable backdrop (`#000000`, `LV_OPA_50`) and a centred `520×360` card (`UI_COLOR_CARD`, radius 14, 1 px `UI_COLOR_LINE` border, `pad_hor = 20`, `pad_ver = 8`, uniform `pad_row = 2`, leaving a `478 × 342 px` content box). Stack elements vertically inside the `342 px` content height so every interactive widget has ≥48×48 px touch target with zero overlap:
  - Title (`21 px`, `font_dmsans_17sb` `line_height = 21`)
  - 4 threshold rows (`48 px` each → `192 px`): label (`font_dmsans_15`, flex-grow), `-` button (`52×48`), value (`88 px` wide, `font_dmmono_14`, centred), `+` button (`52×48`)
  - Error line (`17 px`, `font_dmsans_14` `line_height = 17`, `UI_COLOR_DANGER`)
  - Sound row (`48 px`): `"Sesli uyarı"` (`font_dmsans_15`, flex-grow) + `lv_switch` (`56×30` with `lv_obj_set_ext_click_area(sw, 10)` → `76×50` touch area)
  - Action button row (`48 px`): `Varsayılan` (`132×48`, outline), flex spacer, `İptal` (`104×48`, outline), `10 px` gap, `Kaydet` (`116×48`, primary + disabled style)
  - Total content height: `21 + 192 + 17 + 48 + 48 + 7×2 (pad_row) = 340 px` inside `342 px` content box (`2 px` slack, zero clipping).
- **Rationale**:
  - Satisfies both `docs/design/ui-spec.md §5 & §7` (`520×360`, radius 14, 50 % dark backdrop) and `§6` / FR-014 / SC-007 (every touch target ≥48×48 px) simultaneously with zero overlap and zero spec deviation.
  - Using `lv_layer_top()` ensures the modal sits above the main screen and its clickable backdrop swallows all taps outside the card (FR-001, edge cases).
  - Deleting `s_backdrop` on close releases all overlay widgets and resets `s_backdrop = NULL`, keeping steady-state RAM minimal and enforcing the single-instance guard (FR-015).
- **Alternatives considered**:
  - Increasing card height to `420 px`: unnecessary when exact `520×360` fits all 48×48 targets cleanly.
  - Keeping the overlay permanently allocated and toggling `LV_OBJ_FLAG_HIDDEN`: uses ~3–4 KB LVGL heap permanently even when closed; create-on-open / delete-on-close is cleaner and guarantees fresh working state every time it opens.

---

## R7 — Spinner single-tap and long-press acceleration (`LV_EVENT_LONG_PRESSED_REPEAT`)

- **Decision**: Attach one callback per spinner button listening to `LV_EVENT_PRESSED`, `LV_EVENT_SHORT_CLICKED`, `LV_EVENT_LONG_PRESSED`, and `LV_EVENT_LONG_PRESSED_REPEAT`.
  - On `LV_EVENT_PRESSED`: record `s_press_start_us = esp_timer_get_time()`.
  - On `LV_EVENT_SHORT_CLICKED`: apply `±1` minute (single tap released before LVGL's 400 ms long-press threshold).
  - On `LV_EVENT_LONG_PRESSED`: apply `±1` minute (first repeat at 400 ms).
  - On `LV_EVENT_LONG_PRESSED_REPEAT`: compute `held_us = esp_timer_get_time() - s_press_start_us`; apply `±5` minutes if `held_us >= 2000000`, else `±1` minute (every 100 ms LVGL repeat interval).
  - Clamp each row to its numeric bounds (`Taze`: `1..600` min; `Tam dem`, `Fazla demli`, `Zift`: `1..1440` min) without wrapping, then run `brew_thresholds_check()` immediately to update the value label, error line, and **Kaydet** disabled state.
- **Rationale**:
  - Uses LVGL 8.4's built-in repeat machinery (`LV_EVENT_LONG_PRESSED_REPEAT` as required by `docs/design/ui-spec.md §5`) with zero extra `lv_timer`s.
  - Using `LV_EVENT_SHORT_CLICKED` (instead of `LV_EVENT_CLICKED`) prevents an extra unwanted ±1 step when releasing after a long press, and prevents a step if the user slides their finger off the button to cancel.
  - At LVGL's default 100 ms repeat period, spinning `180` down to `4` takes ~5.2 s (50 min/s after 2 s), allowing all four thresholds to be changed and saved in ~15 s (easily meeting SC-002 < 30 s).
- **Alternatives considered**:
  - Applying the first ±1 on `LV_EVENT_PRESSED`: makes accidental touch-and-drag-off mutate a value.
  - Snapping to multiples of 5 after 2 s: unrequested complication; plain ±5 min steps with clamping match `ui-spec §5` directly.
