# Slice 01 — Board bring-up and project skeleton (M1)

**Feature short name:** `board-bringup` · **Depends on:** 00 · **Parallel with:** 02
**Goal:** a clean ESP-IDF project that drives the display, touch and backlight with the known-good legacy board code, shows a blank LVGL screen with a label, and responds to touch, without tearing.
**Requirements:** NFR-1, NFR-2, NFR-4 (baseline), AC-28 (boot time baseline), AC-30 (unmodified LVGL, no demos). Fixes legacy bugs B11, B12, B13, B14.

## `/speckit-specify` prompt

```text
Feature: device bring-up for the Tea Timer firmware on the Waveshare ESP32-S3-Touch-LCD-4.3 (800×480 touch screen).

Why: every later feature needs a reliable screen and touch input. The legacy firmware worked on this board, but it lived inside a modified copy of the graphics library, wasted half of the flash, left the native USB port disabled, and was hard to build on another machine. We need a clean, portable foundation.

What the user (a developer flashing the board) must get:
1. After flashing and power-on, the screen lights up within 2 seconds and shows a plain placeholder screen with the text "Tea Timer" and a firmware version, with no flicker, tearing or drift.
2. Touching the screen shows the touch coordinates on screen (a temporary diagnostic), proving touch works across the whole 800×480 area.
3. The backlight is on after boot and can be switched off and on by firmware.
4. The board's native USB-C port is usable (USB mode, not CAN mode), and flashing/logs work through the UART USB-C port.
5. The project builds from a clean checkout on another machine with only the standard toolchain installed: no local absolute paths, no modified third-party library, no demo code.
6. The full 16 MB of flash is available, with a partition layout that leaves room for two firmware images (future over-the-air update) and settings storage.

Out of scope: any tea-timer UI, settings, Wi-Fi, sound.

Constraints and context: hardware facts and the known-good bring-up code are in handover/05-hardware.md and handover/reference/board_bringup/ (port, do not rewrite). Legacy issues to fix are B11–B14 in handover/01-legacy-analysis.md §5. Acceptance: AC-28 (boot to first frame < 2 s) and AC-30 (unmodified library from the registry, no demo code) from handover/06-acceptance-criteria.md.
```

## `/speckit-plan` prompt

```text
Tech stack and structure for board-bringup:

- ESP-IDF 5.4.x, target esp32s3. Project layout exactly as handover/03-technical-spec.md §3 (only the parts this slice needs): root CMakeLists.txt (project name tea_timer), sdkconfig.defaults, partitions.csv, main/ (CMakeLists.txt, idf_component.yml, main.c), components/board/.
- Dependencies in main/idf_component.yml: lvgl/lvgl "~8.4.0", espressif/esp_lcd_touch_gt911 "^1". Commit dependencies.lock. LVGL is never modified; no lv_demos include; no LV_USE_DEMO_* or LV_USE_TEA_TIMER.
- Port handover/reference/board_bringup into components/board/ with minimal changes first:
  - waveshare_rgb_lcd_port.c/.h → board_lcd.c/.h; lvgl_port.c/.h kept; Kconfig.projbuild → components/board/Kconfig (keep CONFIG_EXAMPLE_LVGL_PORT_* names or rename to CONFIG_BOARD_LVGL_* consistently).
  - Rename example_/wavesahre_ prefixes to board_; move TAG out of headers into each .c (B12); remove lv_demos include.
  - Then, as a separate commit, replace CH422G magic bytes with a shadow-byte API: board_exio_set(bit, level), board_exio_get(); bit names EXIO_TP_RST=1, EXIO_DISP=2, EXIO_LCD_RST=3, EXIO_SD_CS=4, EXIO_USB_SEL=5 (handover/05-hardware.md §3). Init sequence keeps the GT911 address-select reset (INT GPIO4 low during reset), final state 0x1E (USB mode, SD deselected, backlight on). Public board_backlight_set(bool).
  - Public API: esp_err_t board_init(void) (I2C, CH422G, panel, touch, LVGL port), bool board_lvgl_lock(int timeout_ms), void board_lvgl_unlock(void).
- sdkconfig.defaults = handover/reference/board_bringup/sdkconfig.defaults minus all demo flags and LV_USE_PERF_MONITOR (keep it enabled only behind a debug Kconfig if wanted), plus the additions in handover/03-technical-spec.md §8 (FLASHSIZE_16MB, SPIRAM_FETCH_INSTRUCTIONS, COMPILER_OPTIMIZATION_PERF, custom partition table, LV_FONT_MONTSERRAT_14). Keep 80 MHz flash/PSRAM (handover/05-hardware.md §6 decision). LVGL port settings per 05 §7: task on core 1, prio 2, stack 6 KB (8 if needed), tick 2 ms, avoid-tear mode 3, bounce buffer 10 lines.
- partitions.csv exactly as handover/03-technical-spec.md §8.
- main.c: nvs_flash_init with erase-and-retry, esp_event_loop_create_default, esp_netif_init, board_init, then under the LVGL lock create a placeholder screen (title label, version from esp_app_get_description, touch-coordinate label updated from an LV_EVENT_PRESSING handler). Log the time from boot to first frame.
- App components compile with -Wall -Wextra -Werror (target_compile_options on the component lib); the LVGL lib is not touched and -Wno-format is not used anywhere.
- Testing: build check, then device check on the real board (quickstart.md lists: boot time from log, no tearing when dragging, touch corners, backlight off/on via a temporary long-press, native USB enumerates on a PC).
```

## Notes for tasks / implement
- Order tasks: port as-is → build → flash → **then** refactor (renames, shadow-byte EXIO). Flash after the refactor too.
- Keep `components/board` free of app logic; later slices add `buzzer.c` here (slice 05).
- If the panel shows drift, apply nothing yet; just record it. Drift mitigations belong to slice 06.

## Done when
- `idf.py build` passes with zero warnings in app components; `idf.py flash monitor` shows first frame < 2 s.
- Placeholder screen visible, touch coordinates follow the finger at all four corners, no tearing.
- Native USB port enumerates on a PC; `dependencies.lock` committed and contains no absolute paths.
