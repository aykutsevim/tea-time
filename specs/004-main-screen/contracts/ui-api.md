# Contract: UI, brew_timer, strings, config, assets

## `components/brew_timer/include/brew_timer.h`

```c
#include <stdbool.h>
#include <stdint.h>

void     brew_timer_start(void);       /* no-op if already running; records esp_timer_get_time() */
void     brew_timer_reset(void);       /* no-op if idle */
bool     brew_timer_running(void);
uint32_t brew_timer_elapsed_s(void);   /* 0 when idle; clamped to UINT32_MAX */
```

- No LVGL, no NVS, no logging required. Thread-safe (critical section), non-blocking, callable from any task.
- Extension points for later slices: `brew_timer_resume_from_epoch()` (slice 07). Not part of this slice.

## `components/ui/include/ui.h`

```c
/* Build the main screen and start the refresh timer.
 * Must be called once, from app_main, with board_lvgl_lock() held. */
void ui_main_create(void);
```

Guarantees:

| # | Guarantee |
|---|---|
| U1 | All LVGL work happens in the LVGL task (button callbacks, one 250 ms `lv_timer`) or under the lock in `ui_main_create()` |
| U2 | State, countdown, progress and elapsed text come only from `brew_model` |
| U3 | A widget is modified only when its displayed value changes (RefreshCache, data-model) |
| U4 | Start/Sıfırla changes are painted within the same LVGL cycle (forced refresh) |
| U5 | Header icons (gear, sound, Wi-Fi) are inert in this slice (no event handlers that change state) |
| U6 | Logs `ui: first frame at N ms` once, from `LV_EVENT_DRAW_POST_END` |

## `components/ui/ui_strings.h` — string keys

All user-visible text; `const char *const` in `ui_strings.c` (UTF-8):

| Group | Keys |
|---|---|
| Per state (6) | `ui_str_chip[state]`, `ui_str_title[state]`, `ui_str_desc[state]` |
| Next line | `UI_STR_NEXT_FMT[state]` (`"Taze olmasına %u dk"`, …), `UI_STR_UNDER_MINUTE_FMT[state]` (`"Taze olmasına 1 dk'dan az"`, …), `UI_STR_NEXT_SPOILED` (`"—"`), `UI_STR_IDLE_HINT` |
| Buttons | `UI_STR_BTN_START` (`LV_SYMBOL_PLAY "  Demledim, başlat"`), `UI_STR_BTN_RESET` (`"Sıfırla"`) |
| Elapsed | `UI_STR_ELAPSED_SUFFIX` (`"demlemeden beri"`) |
| Header | `UI_STR_CLOCK_UNSYNCED` (`"--:--"`), `UI_STR_WEEKDAY_UNSYNCED` (`"Saat senkronize edilmedi"`), `UI_STR_DATE_UNSYNCED` (`"--"`) |
| Stage list | `ui_str_stage[5]` (`"Demleniyor"`, `"Taze"`, `"Tam demi"`, `"Hâlâ güzel"`, `"Zift"`), `UI_STR_NOW` (`"şimdi"`), `UI_STR_OFFSET_FMT` (`"+%u dk"`), `UI_STR_NO_TIME` (`"—"`) |
| Debug | `UI_STR_GLYPH_TEST` (`"ş ğ ı İ ç ö ü â Ş Ğ Ç Ö Ü — →"`) |

Rule: no Turkish literal outside `ui_strings.c` (checked in `/speckit-analyze` and by grep in quickstart).

## Kconfig (`components/ui/Kconfig`, menu "Tea Timer UI")

| Symbol | Type / default | Effect |
|---|---|---|
| `CONFIG_TEA_FAST_THRESHOLDS` | bool, n | thresholds 60/120/180/240 s instead of 25/40/120/180 min |
| `CONFIG_TEA_UI_FORCE_STATE` | int 0–6, 0 | debug: 0 = live; 1–6 force IDLE…SPOILED with sample values |
| `CONFIG_TEA_UI_ELAPSED_OFFSET_S` | int 0–359999, 0 | debug: seconds added to the elapsed time of a running brew (e.g. 3590 to check AC-5 59:59 → 1:00:00 in 10 s) |
| `CONFIG_TEA_UI_GLYPH_TEST` | bool, n | debug: show the glyph test lines over the stage list |
| `CONFIG_TEA_UI_PERF_LOG` | bool, n | debug: log refresh-callback max/avg µs once per minute |

## Asset symbols (`components/ui/ui_assets.h`)

```c
LV_FONT_DECLARE(font_dmsans_12b);  LV_FONT_DECLARE(font_dmsans_14);   LV_FONT_DECLARE(font_dmsans_14b);
LV_FONT_DECLARE(font_dmsans_15);   LV_FONT_DECLARE(font_dmsans_17sb); LV_FONT_DECLARE(font_dmsans_31b);
LV_FONT_DECLARE(font_dmmono_14);   LV_FONT_DECLARE(font_dmmono_40);   LV_FONT_DECLARE(font_dmmono_46);
LV_FONT_DECLARE(font_icons_20);
LV_IMG_DECLARE(img_tea_idle);      LV_IMG_DECLARE(img_tea_brewing);
LV_IMG_DECLARE(img_tea_ready);     LV_IMG_DECLARE(img_tea_spoiled);   /* 156x156, keyed; no logo (D2) */
```

## Generator CLI (`tools/`)

| Command (repo root) | Output |
|---|---|
| `npm ci --prefix tools` | pinned `lv_font_conv`, `pngjs` |
| `node tools/gen_fonts.mjs` | `components/ui/fonts/font_*.c` + refreshes the command list in `components/ui/fonts/README.md` |
| `node tools/gen_images.mjs` | `components/ui/images/img_*.c` + `components/ui/images/README.md` |

Both scripts are deterministic (same input → byte-identical output) and exit non-zero on any missing source file or SHA-256 mismatch.
