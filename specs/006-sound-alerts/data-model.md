# Data Model: Sound and Visual Alerts (Slice 05)

## 1. Buzzer Note & Alert Pattern Definitions

Source: `docs/product/functional-spec.md §7a` (`FR-29`, `Q14`), `docs/design/technical-spec.md §4.4a`.

```c
typedef struct {
    uint32_t freq_hz; /* Passive piezo tone frequency in Hz (ignored in active mode) */
    uint16_t on_ms;   /* Tone-on duration in ms */
    uint16_t off_ms;  /* Silence gap after tone in ms */
} buzzer_note_t;
```

| Pattern | Trigger | Notes `{freq_hz, on_ms, off_ms}` | `repeat` | Total Duration | Visual Toast |
|---|---|---|---|---|---|
| `PAT_FRESH_REPEAT` | Forward entry into `BREW_FRESH` | `{2700, 150, 150}`, `{2700, 150, 150}`, `{2700, 150, 9250}` | `6` | 6 bursts at `t = 0, 10, 20, 30, 40, 50 s` (60 s max) | `"Çay hazır!"` (60 s max or until touched) |
| `PAT_PERFECT` | Forward entry into `BREW_PERFECT` | `{2700, 150, 150}`, `{2700, 150, 0}` | `1` | 450 ms (once) | None |
| `PAT_SPOILED` | Forward entry into `BREW_SPOILED` | `{2700, 800, 0}` | `1` | 800 ms (once) | None |
| `PAT_TEST` | Overlay **Test** button tap | `{2700, 150, 150}`, `{2700, 150, 150}`, `{2700, 150, 0}` | `1` | 750 ms (once) | None |

No sound plays on `BREW_IDLE`, `BREW_BREWING`, `BREW_OVER`, or **Demledim, başlat** (`Q14`).

## 2. NVS Keys Added / Used in Slice 05 (Namespace `"teatimer"`)

| Key | NVS Type | Unit / Domain | Default | Status | Notes |
|---|---|---|---|---|---|
| `snd_en` | `u8` | `0` (off) / `1` (on) | `1` (on) | Active (from slice 04) | Now toggled from header icon AND settings overlay |
| `quiet_from` | `u16` | minutes after midnight (`0..1439`) | absent (off) | Active (slice 05) | Present only when quiet hours enabled |
| `quiet_to` | `u16` | minutes after midnight (`0..1439`) | absent (off) | Active (slice 05) | Present only when quiet hours enabled; must differ from `quiet_from` |

### Quiet-Hours Validation & Matching (`brew_quiet_hours_active`)

| Condition | Result |
|---|---|
| `!enabled` | `false` |
| `from_min >= 1440` or `to_min >= 1440` or `now_min >= 1440` | `false` |
| `from_min == to_min` | `false` (empty window treated as off) |
| `from_min < to_min` (daytime, e.g. `13:00–14:00`) | `now_min >= from_min && now_min < to_min` |
| `from_min > to_min` (overnight, e.g. `23:00–07:00`) | `now_min >= from_min || now_min < to_min` |

Clock validity gate in `ui_alerts.c`: quiet hours are evaluated ONLY when `time(NULL) > 1700000000` (`docs/design/technical-spec.md §4.4`).

## 3. Alert & Toast State Machine (`components/ui/ui_alerts.c`)

```text
[Uninitialized (boot)]
   │  first ui_alerts_on_state(s0)
   ▼  (suppressed — 0 sound, 0 toast; s_prev_state = s0)
[Idle / Watching]
   │
   ├─ brew_timer_take_resumed() == true ──► update s_prev_state = state; 0 sound, 0 toast (FR-32)
   │
   ├─ state == BREW_IDLE (Sıfırla) ───────► ui_alerts_stop(): buzzer_stop() + dismiss toast
   │
   ├─ prev == BREW_FRESH && state != BREW_FRESH
   │      └─► dismiss toast + buzzer_stop() (before evaluating new state)
   │
   ├─ brew_alert_state(prev, state) == BREW_FRESH:
   │      ├─► show "Çay hazır!" toast on lv_layer_top() + start 60 s lv_timer (ALWAYS, even muted/quiet)
   │      └─► if sound_allowed(): buzzer_play(PAT_FRESH_REPEAT, 3, 6)
   │
   ├─ brew_alert_state(prev, state) == BREW_PERFECT:
   │      └─► if sound_allowed(): buzzer_play(PAT_PERFECT, 2, 1)
   │
   ├─ brew_alert_state(prev, state) == BREW_SPOILED:
   │      └─► if sound_allowed(): buzzer_play(PAT_SPOILED, 1, 1)
   │
   └─ backward / BREWING / OVER_STEEPED ──► no sound, no toast

[Toast Active (on lv_layer_top())]
   ├─ touch down (LV_EVENT_PRESSED on click catcher) ──► buzzer_stop() immediately
   ├─ touch up (LV_EVENT_RELEASED / PRESS_LOST) ───────► delete click catcher + delete 60 s lv_timer (touch consumed)
   ├─ 60 s lv_timer fires ─────────────────────────────► buzzer_stop() + delete click catcher + delete lv_timer
   ├─ settings_set_sound(false) while active ──────────► buzzer_stop() immediately (toast stays visible)
   └─ Sıfırla or leaving BREW_FRESH ───────────────────► buzzer_stop() + delete click catcher + delete lv_timer
```

## 4. Visual Toast & Updated Overlay Geometry

### `"Çay hazır!"` Toast (`docs/design/ui-spec.md §5a`)

| Element | Parent | Size / Pos | Style |
|---|---|---|---|
| Click catcher (`s_toast_catcher`) | `lv_layer_top()` | `800 × 480` at `(0, 0)` | Transparent (`LV_OPA_TRANSP`), clickable, swallows touch |
| Banner | `s_toast_catcher` | `800 × 120`, centred vertically (`y = 180..300`) | `bg = #F07F3C` (FRESH `bar`), `LV_OPA_COVER`, radius `0`, non-clickable |
| Label `"Çay hazır!"` | Banner | centred | `font_dmsans_31b`, colour `UI_COLOR_BG` (`#15110E`), non-clickable |

### Settings Overlay Sound Row (Updated from Slice 04)

Inside the `520 × 360` modal card (`478 px` content width, `48 px` row height, `pad_column = 18`):

| Element | Size (W × H px) | Touch Target (W × H px) | Notes |
|---|---|---|---|
| `"Sesli uyarı"` label | `flex_grow = 1` | — | `font_dmsans_15`, `UI_COLOR_TEXT_PRIMARY` |
| On/off `lv_switch` | `56 × 30` | `76 × 50` (`ext_click_area 10`) | Synced with `settings_get_sound()` |
| `"Test"` button | `80 × 48` | `80 × 48` | `ui_style_btn_outline`, `font_dmsans_17sb`, plays `PAT_TEST` once |

Horizontal separation between switch hit box and **Test** button: `18 - 10 = 8 px` clean dead zone (zero overlap).
