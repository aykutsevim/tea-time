# Data Model: Board Bring-up

No persistent data. The "entities" are hardware state and configuration.

## BoardExioState (CH422G output shadow byte)

| Bit | Name | Meaning | Value after `board_init()` |
|---|---|---|---|
| 0 | — | not connected | 0 |
| 1 | `BOARD_EXIO_TP_RST` | GT911 reset, active low | 1 (released) |
| 2 | `BOARD_EXIO_DISP` | backlight enable | 1 (on) |
| 3 | `BOARD_EXIO_LCD_RST` | panel reset, active low | 1 (released) |
| 4 | `BOARD_EXIO_SD_CS` | TF card chip select, active low | 1 (deselected) |
| 5 | `BOARD_EXIO_USB_SEL` | 0 = native USB on GPIO19/20, 1 = CAN | 0 (USB) |
| 6–7 | — | unused | 0 |

Final byte: `0x1E`. Source: `docs/hardware/hardware.md §3`.

**Rules**
- Every change is read-modify-write on the shadow byte, followed by one I2C write of the whole byte to command `0x38`; protected by a mutex (callers may be the LVGL task and, later, other tasks).
- The CH422G is put into output mode (`0x24` ← `0x01`) once during init.
- The shadow byte is the source of truth (the CH422G output register is not read back).

**Transitions during init** (R7): `0x2C`-equivalent with TP_RST=0 → INT low → TP_RST=1 → final `0x1E`.

## BoardConfig (Kconfig, `components/board/Kconfig`)

| Symbol (after step 2) | Default (sdkconfig.defaults) | Meaning |
|---|---|---|
| `CONFIG_BOARD_LCD_RGB_BOUNCE_BUFFER_HEIGHT` | 10 | bounce buffer lines |
| `CONFIG_BOARD_LVGL_PORT_TASK_CORE` | 1 | LVGL task core |
| `CONFIG_BOARD_LVGL_PORT_TASK_PRIORITY` | 2 | LVGL task priority |
| `CONFIG_BOARD_LVGL_PORT_TASK_STACK_SIZE_KB` | 6 | LVGL task stack |
| `CONFIG_BOARD_LVGL_PORT_TICK` | 2 | LVGL tick (ms) |
| `CONFIG_BOARD_LVGL_PORT_TASK_MAX_DELAY_MS` / `MIN_DELAY_MS` | 500 / 10 | LVGL task loop bounds |
| `CONFIG_BOARD_LVGL_PORT_AVOID_TEAR_ENABLE` | y | double FB + direct mode |
| `CONFIG_BOARD_LVGL_PORT_AVOID_TEAR_MODE` | 3 | LCD double buffer + LVGL direct mode |
| `CONFIG_BOARD_LVGL_PORT_ROTATION_DEGREE` | 0 | rotation |

## PartitionLayout (`partitions.csv`, technical-spec §8)

| Name | Type | SubType | Offset | Size |
|---|---|---|---|---|
| nvs | data | nvs | 0x9000 | 0x6000 |
| otadata | data | ota | 0xF000 | 0x2000 |
| phy_init | data | phy | 0x11000 | 0x1000 |
| ota_0 | app | ota_0 | 0x20000 | 0x600000 |
| ota_1 | app | ota_1 | 0x620000 | 0x600000 |
| storage | data | nvs | 0xC20000 | 0x10000 |

Flash size 16 MB; ~3.9 MB unallocated after `storage`.

## FirmwareIdentity

| Field | Source | Example |
|---|---|---|
| project name | `project(tea_timer)` | `tea_timer` |
| version | `PROJECT_VER` in root `CMakeLists.txt`, read with `esp_app_get_description()->version` | `0.1.0` |
