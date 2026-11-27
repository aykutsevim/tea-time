# Research: Board Bring-up and Project Skeleton

## R1 — Port strategy

- **Decision**: Two steps. Step 1 copies `waveshare_rgb_lcd_port.c/.h`, `lvgl_port.c/.h`, `Kconfig.projbuild` into `components/board/` with only the edits needed to compile without demo code; it is built, flashed and checked. Step 2 (separate commit) renames to the `board_` API, moves `TAG` into each `.c` (B12), introduces the CH422G shadow-byte API (B14) and renames Kconfig symbols to `CONFIG_BOARD_*`; it is flashed and re-checked.
- **Rationale**: Constitution IV ("ported, not rewritten; change only when necessary"). If step 2 breaks the display, step 1 is a known-good bisect point.
- **Alternatives**: `espressif/esp_lvgl_port` v2 (rewrite, needed only for LVGL 9 — rejected, technical-spec §2); Waveshare BSP component (different structure, not proven by us).

## R2 — I2C driver: legacy vs new

- **Decision**: Keep the legacy `driver/i2c.h` API used by the proven code, and set `CONFIG_I2C_SUPPRESS_DEPRECATE_WARN=y` in `sdkconfig.defaults`.
- **Rationale**: ESP-IDF 5.2+ prints a deprecation `#warning` for the legacy I2C driver; under `-Werror` on `components/board` that would fail the build. The Kconfig switch is an official IDF option, not a compiler flag, so constitution VI ("no `-Wno-format`") stays intact. The legacy code passes `(esp_lcd_i2c_bus_handle_t)I2C_MASTER_NUM` to `esp_lcd_new_panel_io_i2c`, which works with GT911 driver v1 on IDF 5.4.0 (legacy build proved it).
- **Alternatives**: Migrate to `driver/i2c_master.h` + `esp_lcd_new_panel_io_i2c_v2` (cleaner, but changes proven code and touches the GT911 address-select sequence — deferred; record as a candidate for a later hardening task).
- **Risk**: If IDF 5.4.x patch releases remove the legacy path, migrate then.

## R3 — Where registry dependencies are declared

- **Decision**: `components/board/idf_component.yml` declares `lvgl/lvgl: "~8.4.0"` (`public: true`) and `espressif/esp_lcd_touch_gt911: "^1"`. `main/idf_component.yml` is not needed in this slice.
- **Rationale**: The component manager resolves manifests per component; declaring them where they are used keeps `main` thin and lets later `ui` components get LVGL through `REQUIRES board` or their own manifest. One project-level `dependencies.lock` is generated either way.
- **Alternatives**: Manifest in `main/` (slice prompt wording) — works, but makes `board` depend on something `main` declares. The plan prompt's intent (registry + lock) is met.

## R4 — sdkconfig.defaults content

- **Decision**: Start from `docs/legacy/board_bringup/sdkconfig.defaults` and:
  - **remove** `CONFIG_LV_USE_DEMO_WIDGETS`, `CONFIG_LV_USE_TEA_TIMER`, `CONFIG_LV_USE_DEMO_BENCHMARK`, `CONFIG_LV_USE_DEMO_STRESS`, `CONFIG_LV_USE_DEMO_MUSIC`, `CONFIG_LV_DEMO_MUSIC_AUTO_PLAY`, `CONFIG_LV_USE_PERF_MONITOR` (set `=n`), `CONFIG_ESPTOOLPY_FLASHSIZE_8MB`;
  - **add** `CONFIG_ESPTOOLPY_FLASHSIZE_16MB=y`, `CONFIG_SPIRAM_FETCH_INSTRUCTIONS=y`, `CONFIG_COMPILER_OPTIMIZATION_PERF=y`, `CONFIG_PARTITION_TABLE_CUSTOM=y`, `CONFIG_PARTITION_TABLE_CUSTOM_FILENAME="partitions.csv"`, `CONFIG_LV_FONT_MONTSERRAT_14=y`, `CONFIG_I2C_SUPPRESS_DEPRECATE_WARN=y` (R2), `CONFIG_SPIRAM_MEMTEST=n` and `CONFIG_BOOTLOADER_LOG_LEVEL_WARN=y` (R6), `CONFIG_BOARD_LVGL_PORT_TASK_CORE=1`, `CONFIG_BOARD_LVGL_PORT_AVOID_TEAR_ENABLE=y` (mode 3 default), `CONFIG_ESP_CONSOLE_UART_DEFAULT=y` — in step 1 these two LVGL-port lines keep the legacy `CONFIG_EXAMPLE_*` names and are renamed to `CONFIG_BOARD_*` in step 2 (R5, task T026);
  - **keep** 240 MHz CPU, QIO 80 MHz flash, octal PSRAM 80 MHz, `SPIRAM_RODATA`, `FREERTOS_HZ=1000`, 64-byte data cache line, `LV_MEM_CUSTOM`, `LV_MEMCPY_MEMSET_STD`, `LV_COLOR_SCREEN_TRANSP`, `LV_ATTRIBUTE_FAST_MEM_USE_IRAM`, Montserrat 12/16/20/24, `LV_USE_FONT_COMPRESSED`, `LV_USE_LOG`/`LV_LOG_PRINTF`.
- Wi-Fi-related additions from technical-spec §8 (`SOFTAP_SUPPORT`, `TRY_ALLOCATE_WIFI_LWIP`, HTTPD, LWIP sockets) wait for slices 06/08.
- **Rationale**: Exactly the delta technical-spec §8 and hardware §6–7 describe, minus things not needed yet.

## R5 — Kconfig naming

- **Decision**: Step 1 keeps `CONFIG_EXAMPLE_LVGL_PORT_*` / `CONFIG_EXAMPLE_LCD_RGB_BOUNCE_BUFFER_HEIGHT` (verbatim Kconfig, menu renamed "Board"). Step 2 renames all to `CONFIG_BOARD_*` and updates `sdkconfig.defaults` in the same commit.
- **Rationale**: A consistent prefix that matches the component; done in the refactor step so step 1 stays verbatim.

## R6 — Meeting "first frame < 2 s"

- **Decision**: Measure `esp_timer_get_time()` right after the first `lv_refr_now(NULL)` that follows placeholder creation and log `first frame at N ms` (time since app start). Reduce pre-app time with `CONFIG_SPIRAM_MEMTEST=n` (the 8 MB PSRAM test costs several hundred ms) and bootloader log level WARN. Total power-on-to-frame is checked with a stopwatch in quickstart (10 cycles).
- **Rationale**: `esp_timer` starts at app start, so bootloader time is invisible to it; both measurements are needed for SC-001.
- **Consequence**: with the bootloader at WARN, its "SPI Flash Size" and partition-table lines no longer print. The app therefore logs the flash size and every partition itself (task T018), which is what quickstart §2 checks for FR-010.
- **Alternatives**: Fast boot via skipping image validation (`BOOTLOADER_SKIP_VALIDATE_ON_POWER_ON`) — only if still above 2 s.

## R7 — Init order and EXIO end state

- **Decision**: Keep the legacy order: create/init the RGB panel → I2C init → GPIO4 output → CH422G: set outputs (`0x24`←`0x01`), write state with TP_RST low, drive INT (GPIO4) low, ~10 ms, release TP_RST, ~100 ms → GT911 init → LVGL port → register vsync callback. Step 2 changes only the final value: `0x1E` (TP_RST=1, DISP=1, LCD_RST=1, SD_CS=1, USB_SEL=0) instead of the legacy `0x2E` (CAN mode, SD selected).
- **Rationale**: Address selection 0x5D depends on INT being low during the reset release (GT911 datasheet; hardware §2). The order is proven; only the inconsistent final bits are fixed (hardware §3 recommendation).
- **Risk**: SD_CS high and USB_SEL low have no effect on display/touch (pins unrelated); verify native USB enumeration in quickstart.

## R8 — Backlight diagnostic

- **Decision**: A "Backlight test" button on the placeholder screen: on click it calls `board_backlight_set(false)` and starts a one-shot 3 s `lv_timer` that calls `board_backlight_set(true)`. Both run in the LVGL task. Marked `/* DIAG: remove in slice 03 */`.
- **Rationale**: With the backlight off the user cannot see a button to turn it back on; an automatic restore keeps the check one-tap and safe.

## R9 — Warnings in third-party code

- **Decision**: `-Werror` is added only to the `main` and `board` component targets (`target_compile_options(${COMPONENT_LIB} PRIVATE -Wall -Wextra -Werror)`). LVGL is compiled with IDF defaults; no flags are added to it (legacy added `-Wno-format` to LVGL and a global `-Wno-attributes`; both dropped).
- **Rationale**: Constitution VI scope is app components; LVGL warnings, if any, do not fail the build and LVGL stays untouched (constitution IV).
- **Note**: Legacy `lvgl_port.c` uses LVGL-internal `_lv_refr_get_disp_refreshing()`; it is declared in LVGL's public `lv_refr.h` in 8.4, so no warning is expected. If `-Wextra` flags unused parameters in ported code, fix with `(void)param;` (minimal change).
