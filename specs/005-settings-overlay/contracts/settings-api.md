# Contracts: Settings & On-Device Overlay (Slice 04)

## 1. Public `settings` Component API (`components/settings/include/settings.h`)

Thread-safe, LVGL-free configuration service backed by ESP-IDF NVS namespace `"teatimer"`.

```c
#pragma once

#include <stdbool.h>
#include "esp_err.h"
#include "esp_event.h"
#include "brew_model.h"

#ifdef __cplusplus
extern "C" {
#endif

#define SETTINGS_CFG_VER 1u

ESP_EVENT_DECLARE_BASE(SETTINGS_EVENT);

typedef enum {
    SETTINGS_EVENT_THRESHOLDS_CHANGED = 1,
    SETTINGS_EVENT_SOUND_CHANGED,
} settings_event_id_t;

/* Initialize mutex and load persisted values from NVS (read-only).
 * Must be called once after nvs_flash_init() and esp_event_loop_create_default(), before UI/tasks.
 * Missing, corrupt, or version-mismatched data loads defaults cleanly with ZERO NVS writes. */
esp_err_t settings_load(void);

/* Copy active thresholds into *out. Thread-safe. No-op if out == NULL. */
void settings_get_thresholds(brew_thresholds_t *out);

/* Validate via brew_thresholds_valid(t), atomically write cfg_ver + 4 keys + nvs_commit(),
 * log the write, update memory, and post SETTINGS_EVENT_THRESHOLDS_CHANGED.
 * Returns ESP_ERR_INVALID_ARG (without writing) if t == NULL or invalid. */
esp_err_t settings_set_thresholds(const brew_thresholds_t *t);

/* Restore BREW_THRESHOLDS_DEFAULT (25/40/120/180 min) via settings_set_thresholds().
 * Does not modify the sound-alert preference. */
esp_err_t settings_reset_thresholds(void);

/* Return active sound-alert enabled preference (default: true). Thread-safe. */
bool settings_get_sound(void);

/* Write cfg_ver + snd_en + nvs_commit(), log the write, update memory,
 * and post SETTINGS_EVENT_SOUND_CHANGED. */
esp_err_t settings_set_sound(bool enabled);

#ifdef __cplusplus
}
#endif
```

### Contract Rules (`S1`–`S6`)

- **S1 (No boot/background writes)**: `settings_load()`, `settings_get_thresholds()`, and `settings_get_sound()` MUST NEVER open NVS in read-write mode or write to flash (NFR-3, AC-29).
- **S2 (Single validation source)**: `settings_set_thresholds()` MUST reject any input where `!brew_thresholds_valid(t)` with `ESP_ERR_INVALID_ARG` before opening NVS (Constitution II, FR-5, AC-10).
- **S3 (Atomic commit + write logging)**: Every NVS write MUST commit all modified keys in one `nvs_commit()` call and emit an `ESP_LOGI(TAG, "NVS write ...")` entry (Constitution V, AC-29).
- **S4 (Lock ordering)**: `esp_event_post()` MUST be called after releasing the internal `settings` mutex so event handlers calling `settings_get_*()` never deadlock.
- **S5 (Safe fallback)**: Any NVS read error, version mismatch, or invalid persisted thresholds in `settings_load()` MUST log a warning and leave defaults active without crashing or writing.
- **S6 (Event delivery)**: `SETTINGS_EVENT_THRESHOLDS_CHANGED` and `SETTINGS_EVENT_SOUND_CHANGED` are posted with no payload (`NULL, 0`); listeners pull fresh copies via `settings_get_*()`.

---

## 2. Private UI Overlay Interface (`components/ui/ui_settings_overlay.h`)

```c
#pragma once

/* Open the modal "Demleme Süreleri" overlay on lv_layer_top().
 * Must be called from the LVGL task (or under board_lvgl_lock()).
 * No-op if the overlay is already open (FR-015). */
void ui_settings_overlay_open(void);
```

### Contract Rules (`O1`–`O7`)

- **O1 (Single instance)**: Calling `ui_settings_overlay_open()` while already open is a no-op (FR-015).
- **O2 (Modal isolation)**: The overlay lives on `lv_layer_top()` with a full-screen clickable backdrop (`#000000`, `LV_OPA_50`) that prevents clicks from reaching the main screen underneath (FR-001).
- **O3 (Live validation)**: Every `−`/`+` change re-runs `brew_thresholds_check(&s_work_thr)`. When result `!= BREW_THRESHOLDS_OK`, **Kaydet** has `LV_STATE_DISABLED` and the error label displays the Turkish error text in `UI_COLOR_DANGER`; when `BREW_THRESHOLDS_OK`, the error label is `""` and **Kaydet** is enabled (FR-005, AC-10).
- **O4 (Spinner repeat)**: Single tap (`LV_EVENT_SHORT_CLICKED`) steps `±1` min; hold (`LV_EVENT_LONG_PRESSED` / `LV_EVENT_LONG_PRESSED_REPEAT`) repeats `±1` min until `2.0 s` elapsed since `LV_EVENT_PRESSED`, then `±5` min. Values clamp cleanly to `[1, 600]` for `Taze` and `[1, 1440]` for the other three rows (FR-003).
- **O5 (Kaydet / İptal / Varsayılan)**:
  - **Kaydet** (valid only): calls `settings_set_thresholds()` if thresholds changed, `settings_set_sound()` if sound changed, then deletes the overlay (FR-006, FR-011).
  - **İptal**: deletes the overlay with zero `settings_set_*` calls (FR-007).
  - **Varsayılan**: calls `settings_reset_thresholds()` and deletes the overlay without altering the saved sound preference (FR-008, AC-12).
- **O6 (No Test button in slice 04)**: Only the `"Sesli uyarı"` label and switch appear in the sound row; no Test button is created (FR-011).
- **O7 (UI thread safety)**: `ui_main.c` NEVER updates LVGL inside its `SETTINGS_EVENT` callback; the callback only sets `atomic_bool s_settings_dirty`, which the 250 ms `lv_timer` drains to reload `s_thr` and invoke `ui_refresh(true)` (Constitution III, FR-010, AC-11).

---

## 3. UI String Table Additions (`components/ui/ui_strings.h` / `ui_strings.c`)

All Turkish user-visible strings for slice 04 live solely in `components/ui/ui_strings.c` (FR-013, Constitution VI). Every character is verified present in the existing committed fonts (`components/ui/fonts/README.md`).

| Symbol | Value (UTF-8) | Used For |
|---|---|---|
| `UI_STR_SETTINGS_TITLE` | `"Demleme Süreleri"` | Modal card title |
| `ui_str_settings_row[4]` | `{ "Taze", "Tam dem", "Fazla demli", "Zift" }` | Four threshold row labels (`ui-spec §5`) |
| `UI_STR_SETTINGS_MIN_FMT` | `"%u dk"` | Row minute readout |
| `UI_STR_SETTINGS_MINUS` | `"-"` | Decrement button (ASCII `0x2D`) |
| `UI_STR_SETTINGS_PLUS` | `"+"` | Increment button (ASCII `0x2B`) |
| `UI_STR_SETTINGS_SOUND` | `"Sesli uyarı"` | Sound switch row label |
| `UI_STR_SETTINGS_BTN_DEFAULT` | `"Varsayılan"` | Restore defaults button |
| `UI_STR_SETTINGS_BTN_CANCEL` | `"İptal"` | Cancel button |
| `UI_STR_SETTINGS_BTN_SAVE` | `"Kaydet"` | Save button |
| `UI_STR_SETTINGS_ERR_ORDER` | `"Her süre bir öncekinden büyük olmalı"` | `BREW_THRESHOLDS_NOT_INCREASING` |
| `UI_STR_SETTINGS_ERR_RANGE` | `"Süreler geçerli aralık dışında (1-1440 dk)"` | `BREW_THRESHOLDS_OUT_OF_RANGE` |
| `UI_STR_SETTINGS_ERR_WHOLE` | `"Süreler tam dakika olmalı"` | `BREW_THRESHOLDS_NOT_WHOLE_MINUTES` |

---

## 4. Application Init Order (`main/main.c`)

```text
log_flash_layout()
nvs_init()
esp_event_loop_create_default()
esp_netif_init()
settings_load()           <-- NEW (before board_init / ui_main_create)
board_init()
board_lvgl_lock(-1)
  ui_main_create()        <-- loads initial thresholds from settings, subscribes SETTINGS_EVENT
board_lvgl_unlock()
```
