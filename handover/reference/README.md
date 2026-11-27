# Reference code (read-only)

These files are copies from the legacy repo, kept so the new repo does not depend on it.

## `legacy_app/`
- `lv_tea_timer.c/.h` is the old app.
- Only these parts are tea-specific:
  - the state enum and thresholds (lines ~32–46)
  - the start and stop handlers, `get_tea_state`, and `tea_timer_cb` (~256–360)
  - `profile_create` (~362–503)
- Everything else is LVGL widgets-demo leftovers.
- **Do not port this code.** Use it only to check behaviour against the specs.

## `board_bringup/`
Known-good, working on the device. **Port this code** into the new repo's `components/board/`.

| File | Purpose |
|---|---|
| `waveshare_rgb_lcd_port.c/.h` | RGB panel config, I2C init, CH422G writes, GT911 init, backlight |
| `lvgl_port.c/.h` | LVGL v8 display and input drivers, LVGL task and mutex, tear avoidance (direct mode, double FB) |
| `Kconfig.projbuild` | Menu options used by `lvgl_port` (`CONFIG_EXAMPLE_LVGL_PORT_*`) |
| `sdkconfig.defaults` | Working defaults. Remove the `LV_USE_DEMO_*`, `LV_USE_TEA_TIMER` and perf-monitor lines (03 §8) |
| `idf_component.yml`, `CMakeLists.txt`, `project_CMakeLists.txt`, `main.c` | Legacy build glue, for reference |

Porting notes:
- Rename the `example_` and `wavesahre_` (sic) prefixes to `board_`.
- Move `TAG` out of the header (legacy bug B12).
- Remove the `#include "lv_demos.h"`.
