# Data Model: Settings Persistence and On-Device Overlay (Slice 04)

## 1. NVS Schema (Namespace `"teatimer"`, Default `nvs` Partition)

Source: `docs/design/technical-spec.md §4.3`. Keys used in slice 04 are marked **Active**; later-slice keys are **Reserved** (neither read nor written in slice 04).

| Key | NVS Type | Unit / Domain | Default | Status (Slice 04) | Notes |
|---|---|---|---|---|---|
| `cfg_ver` | `u8` | version integer | `1` (`SETTINGS_CFG_VER`) | Active | Written on every save; mismatch on load triggers safe fallback to defaults |
| `t_fresh` | `u32` | seconds (`60..36000`, multiple of 60) | `1500` (25 min) | Active | Cumulative Brewing → Fresh threshold |
| `t_perfect` | `u32` | seconds (`120..86280`, multiple of 60) | `2400` (40 min) | Active | Cumulative Fresh → Perfect threshold |
| `t_over` | `u32` | seconds (`180..86340`, multiple of 60) | `7200` (120 min) | Active | Cumulative Perfect → Over-steeped threshold |
| `t_spoiled` | `u32` | seconds (`240..86400`, multiple of 60) | `10800` (180 min) | Active | Cumulative Over-steeped → Spoiled threshold |
| `snd_en` | `u8` | `0` (off) / `1` (on) | `1` (on) | Active | Persisted sound-alert preference (FR-31) |
| `quiet_from` | `u16` | minutes after midnight | absent | Reserved (slice 05/08) | Quiet hours start |
| `quiet_to` | `u16` | minutes after midnight | absent | Reserved (slice 05/08) | Quiet hours end |
| `tz` | `str` (≤64) | POSIX TZ string | `"<+03>-3"` | Reserved (slice 07/08) | Local time zone |
| `brew_start` | `i64` | Unix epoch seconds | absent | Reserved (slice 07) | Active synced brew start time |

### Load & Fallback Rules (`settings_load()`)

1. Start from in-memory defaults: `thresholds = BREW_THRESHOLDS_DEFAULT` (`1500/2400/7200/10800` s), `sound_enabled = true`.
2. Open namespace `"teatimer"` with `NVS_READONLY`.
   - `ESP_ERR_NVS_NOT_FOUND` → keep defaults, return `ESP_OK` (fresh flash; **0 writes**).
   - Any other error → log warning, keep defaults, return error or `ESP_OK`? Return `ESP_OK` after logging warning so the device always boots cleanly into defaults rather than aborting `app_main()`.
3. Read `cfg_ver` (`u8`). If missing or `cfg_ver != 1` → log warning, close handle, keep defaults (**0 writes**).
4. Read `t_fresh`, `t_perfect`, `t_over`, `t_spoiled` (`u32`) into a local `brew_thresholds_t tmp`:
   - All 4 present AND `brew_thresholds_valid(&tmp)` → accept `tmp`.
   - All 4 absent (`ESP_ERR_NVS_NOT_FOUND`) → keep `BREW_THRESHOLDS_DEFAULT` (valid case when only `snd_en` was saved).
   - Partial or invalid (`!brew_thresholds_valid(&tmp)`) → log warning, keep `BREW_THRESHOLDS_DEFAULT`.
5. Read `snd_en` (`u8`):
   - Present and `val <= 1` → accept `val != 0`.
   - Absent → keep default `true`.
   - Corrupt (`val > 1`) → log warning, keep default `true`.
6. Close handle and log the active settings.

## 2. In-Memory Settings State (`components/settings/settings.c`)

Protected by a statically allocated FreeRTOS mutex (`StaticSemaphore_t`):

| Field | C Type | Initial Value | Mutated By |
|---|---|---|---|
| `s_thresholds` | `brew_thresholds_t` | `BREW_THRESHOLDS_DEFAULT_INIT` | `settings_load()`, `settings_set_thresholds()`, `settings_reset_thresholds()` |
| `s_sound_enabled` | `bool` | `true` | `settings_load()`, `settings_set_sound()` |
| `s_mutex` | `SemaphoreHandle_t` | initialized in `settings_load()` | internal |

## 3. Overlay Working State (`components/ui/ui_settings_overlay.c`)

Lives exclusively in the LVGL task while the modal overlay is open; reset on every open and discarded on **İptal**.

| Field | C Type | Bounds / Meaning |
|---|---|---|
| `s_backdrop` | `lv_obj_t *` | `NULL` when closed; non-NULL enforces single-instance guard (FR-015) |
| `s_work_thr` | `brew_thresholds_t` | Working copy in seconds (always multiples of 60); initialized from `settings_get_thresholds()` |
| `s_orig_thr` | `brew_thresholds_t` | Snapshot at open time (used to detect threshold changes on **Kaydet**) |
| `s_work_sound` | `bool` | Working copy of **Sesli uyarı** switch; initialized from `settings_get_sound()` |
| `s_orig_sound` | `bool` | Snapshot at open time (used to detect sound changes on **Kaydet**) |
| `s_press_start_us` | `int64_t` | `esp_timer_get_time()` at `LV_EVENT_PRESSED` for 2 s acceleration threshold |

### Spinner Row Bounds & Validation Mapping

| Row Index | Field | Label (`ui_strings.c`) | Min (min) | Max (min) |
|---|---|---|---|---|
| 0 | `t_fresh_s` | `"Taze"` | `1` | `600` |
| 1 | `t_perfect_s` | `"Tam dem"` | `1` | `1440` |
| 2 | `t_over_s` | `"Fazla demli"` | `1` | `1440` |
| 3 | `t_spoiled_s` | `"Zift"` | `1` | `1440` |

On every spinner step, the overlay calls `brew_thresholds_check(&s_work_thr)`:

| Result (`brew_thresholds_result_t`) | Error Label Text | **Kaydet** State |
|---|---|---|
| `BREW_THRESHOLDS_OK` | `""` (empty) | Enabled |
| `BREW_THRESHOLDS_NOT_INCREASING` | `UI_STR_SETTINGS_ERR_ORDER` (`"Her süre bir öncekinden büyük olmalı"`) | Disabled |
| `BREW_THRESHOLDS_OUT_OF_RANGE` | `UI_STR_SETTINGS_ERR_RANGE` (`"Süreler geçerli aralık dışında (1-1440 dk)"`) | Disabled |
| `BREW_THRESHOLDS_NOT_WHOLE_MINUTES` | `UI_STR_SETTINGS_ERR_WHOLE` (`"Süreler tam dakika olmalı"`) | Disabled |

## 4. State Transitions (Live Re-Evaluation & Persistence)

```text
[Overlay Closed]
   │  tap gear icon (if s_backdrop == NULL)
   ▼
[Overlay Open: Working Copy Valid] ◄───────────┐
   │  tap/hold −/+ (clamped)                   │  adjust back to valid set
   ▼                                           │
brew_thresholds_check(&s_work_thr) ──(OK)──────┤
   │ (NOT_INCREASING / OUT_OF_RANGE)           │
   ▼                                           │
[Overlay Open: Working Copy Invalid] ──────────┘
   │  Kaydet disabled, error line visible
   │
   ├─ tap İptal (from Valid or Invalid) ──► close overlay, 0 NVS writes
   ├─ tap Varsayılan (from Valid or Invalid) ──► settings_reset_thresholds()
   │                                              └─ 1 NVS commit + log + SETTINGS_EVENT_THRESHOLDS_CHANGED
   │                                              └─ close overlay
   └─ tap Kaydet (only from Valid) ──► if thr changed: settings_set_thresholds() (1 commit + log + event)
                                       if snd changed: settings_set_sound()      (1 commit + log + event)
                                       close overlay

[Main Screen Refresh Loop (250 ms lv_timer)]
   SETTINGS_EVENT received on esp_event task
       └─ atomic_store(&s_settings_dirty, true)        (no LVGL calls)
   Next 250 ms tick on LVGL task:
       └─ if atomic_exchange(&s_settings_dirty, false):
              settings_get_thresholds(&s_thr)
              ui_refresh(true)                         (cache invalidated; stage offsets, state, ring, marker, countdown recomputed; brew_timer untouched)
```

## 5. Overlay Geometry (`520 × 360`, Centred on `800 × 480`)

| Element | Size (W × H px) | Touch Area (W × H px) | Notes |
|---|---|---|---|
| Backdrop (`lv_layer_top()`) | `800 × 480` | `800 × 480` | `#000000` at `LV_OPA_50`, swallows background taps |
| Modal card | `520 × 360` | — | `UI_COLOR_CARD`, radius 14, 1 px `UI_COLOR_LINE` border, `pad_hor 20`, `pad_ver 8`, `pad_row 2` (content box `478 × 342`) |
| Title `"Demleme Süreleri"` | `478 × 21` | — | `font_dmsans_17sb` (`line_height = 21`), `UI_COLOR_TEXT_PRIMARY` |
| 4 × Threshold rows | `478 × 48` each | `−` / `+` buttons `52 × 48` | Label (`font_dmsans_15`), value (`88 px`, `font_dmmono_14`) |
| Error line | `478 × 17` | — | `font_dmsans_14` (`line_height = 17`), `UI_COLOR_DANGER`, reserved height so layout never jumps |
| Sound row | `478 × 48` | Switch `76 × 50` (`56×30` + `ext_click_area 10`) | `"Sesli uyarı"` (`font_dmsans_15`) + `lv_switch`; Test button omitted in slice 04 |
| Action row | `478 × 48` | `Varsayılan` `132×48`, `İptal` `104×48`, `Kaydet` `116×48` | Outline / Outline / Primary (+ disabled style) |

Vertical budget inside `520 × 360` card: border `2×1` + `pad_ver` `2×8` = `18 px` chrome → `342 px` content box. Content sum: `21 (title) + 4×48 (rows) + 17 (error) + 48 (sound) + 48 (actions) + 7×2 (uniform pad_row) = 340 px` (`2 px` slack, zero clipping).
