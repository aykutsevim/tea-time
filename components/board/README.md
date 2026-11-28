# components/board

Board support for the **Waveshare ESP32-S3-Touch-LCD-4.3** (ST7262 800×480 RGB panel, GT911 touch, CH422G IO expander): RGB panel, I2C, touch, backlight, and the LVGL 8.4 port (task, tick, tear-free double buffering in direct mode).

## Public API

- [`include/board.h`](include/board.h): `board_init()`, `board_lvgl_lock()` / `board_lvgl_unlock()`, `board_backlight_set()`, `BOARD_LCD_H_RES` / `BOARD_LCD_V_RES`
- [`include/board_exio.h`](include/board_exio.h): CH422G outputs by name (`BOARD_EXIO_TP_RST`, `_DISP`, `_LCD_RST`, `_SD_CS`, `_USB_SEL`)
- [`include/buzzer.h`](include/buzzer.h): non-blocking external buzzer driver (`buzzer_init()`, `buzzer_play()`, `buzzer_stop()`) on `CONFIG_TEA_BUZZER_GPIO` (default GPIO6, HY2.0 Sensor AD header, `docs/hardware/hardware.md §2a`); Kconfig `Board -> Buzzer` supports passive PWM (`~2.7 kHz`), active GPIO (`CONFIG_TEA_BUZZER_ACTIVE`), and active-low (`CONFIG_TEA_BUZZER_ACTIVE_LOW`) modules

Contract and guarantees: [`specs/002-board-bringup/contracts/board-api.md`](../../specs/002-board-bringup/contracts/board-api.md). Every `lv_*` call from a task other than the LVGL task must hold `board_lvgl_lock()`.

## Origin

Ported from the known-good legacy code in [`docs/legacy/board_bringup/`](../../docs/legacy/board_bringup/) (constitution IV: port, don't rewrite). Changes:

| Change | Why |
|---|---|
| `waveshare_*` / `example_*` names → `board_*`, Kconfig `EXAMPLE_*` → `BOARD_*` (menu "Board") | consistent naming |
| `TAG` moved out of the header into each `.c` | legacy bug B12 |
| CH422G magic bytes → mutex-protected shadow byte (`board_exio.c`) | legacy bug B14 |
| Final EXIO state `0x1E` (USB mode, SD deselected) instead of `0x2E` (CAN mode, SD selected) | native USB port works (hardware §3) |
| Touch init failure is logged, not fatal | display still comes up |
| `esp_lcd_touch_get_coordinates()` → `esp_lcd_touch_get_data()` | old API deprecated in `esp_lcd_touch` 1.2 |
| `scl_speed_hz = 0` in the GT911 IO config | GT911 driver 1.2 sets it, the legacy I2C bus path rejects it |
| Demo UI removed, no `-Wno-format` / `-Wno-attributes` | AC-30, constitution VI |

The legacy I2C driver (`driver/i2c.h`) is kept on purpose; its build-time deprecation warning is silenced with `CONFIG_I2C_SUPPRESS_DEPRECATE_WARN` (research R2). A runtime log line `i2c: This driver is an old driver` is expected.

## Known limitation

After a PC has been connected to the **native** USB-C port, the **UART** port stops answering (`No serial data received`, no boot log) — and it stays that way after unplugging the native cable until the board is **power-cycled** (seen in slices 01 and 03). Either flash over the native port (it appears as "USB JTAG/serial debug unit"), or unplug the native cable and power-cycle before using the UART. See `specs/002-board-bringup/quickstart.md` and `specs/004-main-screen/quickstart.md` results.
