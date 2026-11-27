# CLAUDE.md — Tea Timer (ESP32-S3 + LVGL)

## Project
A single-screen tea brew timer on a Waveshare ESP32-S3-Touch-LCD-4.3 (800×480). It shows the brew state (text, colour, image), configurable stage intervals, Wi-Fi provisioning through a SoftAP captive portal, SNTP time, and the current date and time. The UI language is Turkish.

Start at `docs/README.md`. Requirement IDs (FR-x, NFR-x, AC-x) come from `docs/product/`; decisions (Q-x, D-x) from `docs/product/decisions.md`. Roadmap and Spec Kit slice prompts: `docs/roadmap.md` and `docs/slices/`. UI layout, palette and fonts: `docs/design/ui-spec.md`. Source images: `assets/images/`.

## Hardware
- Waveshare ESP32-S3-Touch-LCD-4.3: ESP32-S3-WROOM-1-N16R8 module, ST7262 800×480 RGB panel, GT911 touch, CH422G IO expander.
- There is no RTC; the clock comes from SNTP.
- Pin map, EXIO bits and caveats: `docs/hardware/hardware.md`. Schematic: `docs/hardware/datasheets/`.
- Flash and monitor through the USB-C port marked UART (CH343P).

## Stack
- ESP-IDF 5.4.x, target esp32s3
- LVGL 8.4.0 from the component registry. **Never modify LVGL sources.**
- `espressif/esp_lcd_touch_gt911`

## Commands
- Activate ESP-IDF 5.4.x first (PowerShell): `. <IDF_PATH>\export.ps1` (if it fails with "Cannot import click", put the ESP-IDF bundled Python 3.11 from `<IDF_TOOLS_PATH>\tools\idf-python\3.11.x` first on `PATH`)
- Build: `idf.py build`
- Flash and monitor: `idf.py -p <PORT> flash monitor` — use the UART port (CH343). After a PC has been connected to the native USB port, the UART stops responding (no flashing, no log) until the board is power-cycled with the native cable unplugged; alternatively flash via the native port ("USB JTAG/serial debug unit")
- Host tests: see `components/brew_model/test/README.md`

## Architecture rules
- `components/brew_model` is pure C: no LVGL, FreeRTOS or ESP-IDF includes. All state logic goes here and is unit-tested.
- Every `lv_*` call from outside the LVGL task must be wrapped in `lvgl_port_lock()` / `lvgl_port_unlock()`. Network and settings event handlers never call LVGL directly. They signal the UI, and a UI `lv_timer` applies the changes.
- Update widgets only when their value changes.
- NVS writes only on user actions (Start, Reset, Save).
- All user-visible strings live in `components/ui/ui_strings.c`.
- Fonts are custom-generated with Turkish glyphs (`components/ui/fonts/README.md` holds the exact `lv_font_conv` commands).
- The board code in `components/board` is ported from known-good legacy code (`docs/legacy/board_bringup/`). Change it only when necessary.
- Nothing under `docs/legacy/` is compiled or ported except `board_bringup/` (see `docs/legacy/README.md`).

## Conventions
- C11, `-Wall -Wextra -Werror` on app components, `PRIu32`/`PRId64` for format specifiers.
- One `static const char *TAG` per `.c` file that logs (never in a header); files that do not log (pure logic, host tests) define none.
- Work milestone by milestone (`docs/design/technical-spec.md` §10). Finish each with a buildable, flashable state.
