# Legacy material

Copies from the legacy firmware repository, kept so this repo does not depend on it. **Nothing here is compiled**: ESP-IDF builds only `main/` and `components/`.

| Item | Status | Used by |
|---|---|---|
| [legacy-analysis.md](legacy-analysis.md) | Analysis of the old app: what it did, what to keep, bugs B1–B14 | All slices (bug fixes are traced in `docs/roadmap.md` §4) |
| [app/](app/) | **Reference only — do not compile or port** | Behaviour checks against the specs |
| [lvgl8_c_arrays/](lvgl8_c_arrays/) | **Reference only — do not compile** | None. Slice 03 regenerates images from `assets/images/` |
| [board_bringup/](board_bringup/) | **Port source for slice 01** — known-good on the device | Slice 01 ports it into `components/board/` |

## `app/`
- `lv_tea_timer.c/.h` is the old app.
- Only these parts are tea-specific:
  - the state enum and thresholds (lines ~32–46)
  - the start and stop handlers, `get_tea_state`, and `tea_timer_cb` (~256–360)
  - `profile_create` (~362–503)
- Everything else is LVGL widgets-demo leftovers.
- **Do not port this code.** Use it only to check behaviour against the specs.

## `lvgl8_c_arrays/`
- The legacy LVGL **v8** conversions of the tea images and logo (`LV_IMG_CF_TRUE_COLOR_ALPHA`, except `cay_acik.c`, which is `LV_IMG_CF_INDEXED_4BIT` and visibly posterised).
- Kept only as a record. Generate fresh arrays from the PNGs in `assets/images/` (see `assets/README.md`); never compile two files that define the same symbol (legacy bug B3).

## `board_bringup/`
Known-good, working on the device. **Port this code** into the firmware's `components/board/` (slice 01, technical-spec §3).

| File | Purpose |
|---|---|
| `waveshare_rgb_lcd_port.c/.h` | RGB panel config, I2C init, CH422G writes, GT911 init, backlight |
| `lvgl_port.c/.h` | LVGL v8 display and input drivers, LVGL task and mutex, tear avoidance (direct mode, double FB) |
| `Kconfig.projbuild` | Menu options used by `lvgl_port` (`CONFIG_EXAMPLE_LVGL_PORT_*`) |
| `sdkconfig.defaults` | Working defaults. Remove the `LV_USE_DEMO_*`, `LV_USE_TEA_TIMER` and perf-monitor lines (technical-spec §8) |
| `idf_component.yml`, `CMakeLists.txt`, `project_CMakeLists.txt`, `main.c` | Legacy build glue, for reference |

Porting notes:
- Rename the `example_` and `wavesahre_` (sic) prefixes to `board_`.
- Move `TAG` out of the header (legacy bug B12).
- Remove the `#include "lv_demos.h"`.
- Replace the CH422G magic bytes with a shadow-byte API (hardware §3, legacy bug B14).
