# components/settings

Persistent device configuration backed by ESP-IDF NVS (default `nvs` partition, namespace `"teatimer"`), with no LVGL dependency.

## Schema (`docs/design/technical-spec.md §4.3`)

| Key | Type | Default | Status |
|---|---|---|---|
| `cfg_ver` | `u8` | `1` | Active (slice 04) |
| `t_fresh` | `u32` | `1500` s (25 min) | Active (slice 04) |
| `t_perfect` | `u32` | `2400` s (40 min) | Active (slice 04) |
| `t_over` | `u32` | `7200` s (120 min) | Active (slice 04) |
| `t_spoiled` | `u32` | `10800` s (180 min) | Active (slice 04) |
| `snd_en` | `u8` | `1` (on) | Active (slice 04) |
| `quiet_from` / `quiet_to` | `u16` | absent (off) | Active (slice 05; web UI in slice 08) |
| `tz` | `str` (≤64) | `"<+03>-3"` | Active (slice 07; web UI in slice 08) |
| `brew_start` | `i64` | absent | Active (slice 07; written on synced Start, cleared on Reset) |

## Threading & Events

- All in-memory reads/writes are guarded by a statically allocated FreeRTOS mutex; getters copy values out.
- `esp_event_post(SETTINGS_EVENT, ...)` is always called **outside** the mutex so listeners can call `settings_get_*()` safely.
- Event IDs: `SETTINGS_EVENT_THRESHOLDS_CHANGED`, `SETTINGS_EVENT_SOUND_CHANGED`, `SETTINGS_EVENT_QUIET_CHANGED`, `SETTINGS_EVENT_TZ_CHANGED`.
- Listeners in UI code MUST NOT call LVGL from the event callback — set an atomic dirty flag drained by the LVGL task timer (Constitution III).

## Flash-Wear Rule (NFR-3, AC-29)

- `settings_load()` opens `"teatimer"` with `NVS_READONLY` and **never writes** (missing, corrupt, or version-mismatched keys silently fall back to defaults).
- Writes occur **only** on explicit user actions (`settings_set_thresholds()`, `settings_reset_thresholds()`, `settings_set_sound()`).
- Threshold writes validate via `brew_thresholds_valid()` first, write all four keys + `cfg_ver` in a single `nvs_commit()`, and log `NVS write ...` at `ESP_LOGI`.
