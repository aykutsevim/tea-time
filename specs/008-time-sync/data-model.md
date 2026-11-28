# Data Model: Internet Time Sync, Turkish Clock & Brew Resume (Slice 07)

**Feature**: `008-time-sync` | **Date**: 2026-11-28

## 1. NVS Schema Additions (`components/settings`, namespace `"teatimer"`)

Matches `docs/design/technical-spec.md §4.3`:

| Key | NVS Type | Default | Constraints | Written When |
|---|---|---|---|---|
| `tz` | `str` | `"<+03>-3"` | `1 <= strlen <= 64` (buffer `65` B incl. NUL) | Explicit `settings_set_tz()` only (logged) |
| `brew_start` | `i64` | absent (`0` in RAM) | Unix epoch `> 0` | Written once on synced Start; erased on Reset (only if present) or stale/invalid discard on resume (logged) |

Existing keys (`cfg_ver`, `t_fresh`, `t_perfect`, `t_over`, `t_spoiled`, `snd_en`, `quiet_from`, `quiet_to`) remain unchanged. `settings_load()` remains strictly read-only (`0` NVS writes).

## 2. Brew Resume Arithmetic (`components/brew_model`)

`brew_resume_elapsed_s(int64_t saved_start_epoch, int64_t now_epoch, uint32_t *out_elapsed_s)`:

| Condition | Result | `*out_elapsed_s` | Runtime Action (`brew_timer`) |
|---|---|---|---|
| `saved_start_epoch <= 0` | `false` | untouched | No saved brew; stay IDLE |
| `now_epoch < saved_start_epoch` | `false` | untouched | Future timestamp; log, clear NVS `brew_start`, stay IDLE |
| `0 <= now_epoch - saved_start_epoch <= 604800` (7 d) | `true` | `now_epoch - saved_start_epoch` | Resume brew silently (`s_resumed = true`, `start_us = now_us - elapsed * 1e6`) |
| `now_epoch - saved_start_epoch > 604800` | `false` | untouched | Stale (`> 7 d`); log, clear NVS `brew_start`, stay IDLE |

## 3. Runtime State in `components/brew_timer`

| Field | Type | Meaning |
|---|---|---|
| `s_running` | `bool` | Active brew session |
| `s_start_us` | `int64_t` | Monotonic start timestamp (`esp_timer_get_time()` basis; may be negative after long resume — `now_us - s_start_us` remains exact!) |
| `s_start_epoch` | `int64_t` | Wall-clock Unix epoch at Start (`> 0` only if started with valid clock or resumed from NVS; `0` if started unsynced) |
| `s_resumed` | `bool` | Set `true` on NVS resume; consumed & cleared once by `brew_timer_take_resumed()` in `ui_alerts` (`FR-32`) |

### State Transitions

```text
Boot:
  - settings_load() reads saved brew_start (0 writes)
  - time_sync_start() applies TZ from settings, arms SNTP on NET_EVENT_GOT_IP
  - brew_timer_init() registers TIME_EVENT_SYNCED handler

On Start (user tap):
  - clock valid  --> s_running=true, s_start_us=now_us, s_start_epoch=now_epoch, settings_set_brew_start(now_epoch) [1 NVS write, logged]
  - clock invalid -> s_running=true, s_start_us=now_us, s_start_epoch=0 [0 NVS writes]

On Reset (user tap):
  - s_running=false, s_start_us=0, s_start_epoch=0, s_resumed=false
  - settings_clear_brew_start() [1 NVS erase if previously saved; 0 writes if unsynced]

On TIME_EVENT_SYNCED (Core-0 sys_evt):
  - if s_boot_resume_done: strict no-op (0 NVS writes on hourly resync!)
  - s_boot_resume_done = true
  - saved = settings_get_brew_start()
  - if saved <= 0: no-op
  - else if s_running && s_start_epoch == 0: discard stale pre-reboot saved start (settings_clear_brew_start) without disturbing running unsynced brew
  - else if s_running: no-op (already a fresh synced brew)
  - else if brew_resume_elapsed_s(saved, now_epoch, &elapsed_s):
      s_running=true, s_start_us=now_us - elapsed_s*1e6, s_start_epoch=saved, s_resumed=true
  - else (future or > 7 days):
      settings_clear_brew_start() [logged], stay IDLE
```

## 4. Header Clock & Stage List Geometry (`components/ui/ui_main.c`)

Right column (`COL_X = 352`, `COL_W = 424`, `COL_RIGHT = 776`, `HEADER_TOP = 24`, `HEADER_LINE_Y = 86`):

- **Weekday (`s_weekday`)**: `(352, 24)`, `font_dmsans_14`, `UI_COLOR_MUTED`. Unsynced: `"Saat senkronize edilmedi"`; synced: `ui_str_weekday[tm.tm_wday]` (e.g. `"Cuma"`).
- **Date (`s_date`)**: `(352, 46)`, `font_dmsans_17sb`, `UI_COLOR_TEXT_PRIMARY`. Unsynced: `"--"`; synced: `"%d %s %d"` (`tm.tm_mday`, `ui_str_month[tm.tm_mon]`, `tm.tm_year + 1900`, e.g. `"27 Kasım 2026"`).
- **Header icons (gear, sound, Wi-Fi)**: `48×56 px` visual boxes with `ext_click_area = 4` (`56×64 px` touch target ≥ `56×56`, `D3`), positioned at `x = 478` (gear), `x = 526` (sound), `x = 574` (Wi-Fi), `y = 30`.
- **Clock (`s_clock` + `s_clock_sec`)** inside right-aligned flex row container (`x = 626`, `w = 150`, ending at `x = 776`, `LV_FLEX_ALIGN_END`, `LV_FLEX_ALIGN_END`):
  - Synced: `s_clock` (`font_dmmono_40`, `UI_COLOR_TEXT_PRIMARY`, `"%02d:%02d"`) + visible `s_clock_sec` (`font_dmmono_16`, `UI_COLOR_MUTED`, `":%02d"`, bottom-padded for baseline alignment).
  - Unsynced: `s_clock_sec` hidden (`LV_OBJ_FLAG_HIDDEN`); `s_clock` shows `"--:--"` automatically right-aligned at `x = 776`.
- **Stage List Time Column (`s_row_time[0..4]`)**:
  - When `running && time_sync_is_valid()` and `start_epoch = brew_timer_start_epoch() > 0`:
    - Stage `i` offset in seconds `off[i] = { 0, t_fresh_s, t_perfect_s, t_over_s, t_spoiled_s }`.
    - `time_t ts = (time_t)(start_epoch + (int64_t)off[i])`; `localtime_r(&ts, &lt)`; format `"%02d:%02d"` (`lt.tm_hour`, `lt.tm_min`).
  - Otherwise (idle or clock not synced): `"—"` (`UI_STR_NO_TIME`).

## 5. `GET /api/status` Time Fields (`components/web/web_server.c`)

- When `time_sync_is_valid() == false`: `"time_synced": false`, `"now": null`.
- When `time_sync_is_valid() == true`: `"time_synced": true`, `"now": "2026-11-28T14:05:12+03:00"` (local ISO-8601 formatted from `localtime_r`, inserting `:` into `%z` offset `+0300` → `+03:00`).
