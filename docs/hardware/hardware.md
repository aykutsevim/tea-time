# Target Device & Board Bring-up

**Target:** Waveshare **ESP32-S3-Touch-LCD-4.3** (SKU 25948, touch version).

Sources:
- the Waveshare docs at <https://docs.waveshare.com/ESP32-S3-Touch-LCD-4.3> (overview, Resources, ESP-IDF and FAQ pages, read 2026-11-27)
- the board schematic in `datasheets/`
- the legacy bring-up code in `reference/board_bringup/`, which is known to work on the device

Items marked *(schematic)* or *(legacy)* are not stated on the web page and were taken from those sources.

## 1. Device specifications

| Item | Value |
|---|---|
| Module | **ESP32-S3-WROOM-1-N16R8** |
| CPU | Xtensa LX7 dual-core, up to 240 MHz |
| Memory | 512 KB SRAM, 384 KB ROM, **16 MB flash**, **8 MB octal PSRAM** |
| Wireless | 2.4 GHz Wi-Fi 802.11 b/g/n, Bluetooth 5 LE, onboard antenna |
| Display | 4.3" IPS, **800 × 480**, 65K colours (RGB565), parallel RGB interface, 160° viewing angle, 270 cd/m² |
| Display driver IC | **ST7262** (RGB-only, no SPI init sequence needed) |
| Touch | Capacitive, **GT911**, I2C, 5 points, interrupt supported, tempered glass |
| Backlight | MP3302 boost LED driver, enabled by CH422G **EXIO2**. **On/off only; no PWM dimming** without hardware rework |
| IO expander | **CH422G** on I2C (touch reset, backlight, LCD reset, SD CS, USB/CAN select) |
| USB | 2 × USB-C: **UART port** (CH343P → UART0, GPIO43/44) and **native USB port** (GPIO19/20, through the FSUSB42 mux that it shares with CAN) |
| Other interfaces | CAN (TJA1051), RS485 (SP3485, auto direction), I2C header (HY2.0 4P), sensor ADC header (HY2.0 3P), TF card (SPI) |
| Power | USB-C 5 V, about 450 mA. Factory firmware draws about 1.28 W |
| Battery | Optional single-cell 3.7 V Li-ion on a PH2.0 2P connector. CS8501 charger/boost, 580 mA charge current (set by R45) |
| Buttons / LEDs | BOOT, RESET / PWR, CHG, DONE (no user LED) |
| RTC | **None on this board**. The Resources page lists a PCF85063A datasheet, but no RTC chip is in the schematic. The clock must come from SNTP (functional-spec §5) |
| Buzzer / audio | **None.** No buzzer, speaker, amplifier, I2S codec or microphone on the board. For sound alerts, connect an **external piezo buzzer** to the Sensor AD header (§2a) |
| Size | 106.1 × 67.8 mm (touch version) |
| Operating temperature | 0 to 65 °C |

> The legacy `sdkconfig.defaults` sets **8 MB flash**. The module actually has **16 MB**. The new repo uses 16 MB (technical-spec §8).

## 2. GPIO map

### RGB LCD (ST7262), 16-bit RGB565
The panel exposes 24 data lines. Only the upper bits (R3–R7, G2–G7, B3–B7) are wired.

| ESP32-S3 driver index | GPIO | Panel line |
|---|---|---|
| DATA0 | 14 | B3 |
| DATA1 | 38 | B4 |
| DATA2 | 18 | B5 |
| DATA3 | 17 | B6 |
| DATA4 | 10 | B7 |
| DATA5 | 39 | G2 |
| DATA6 | 0 | G3 |
| DATA7 | 45 | G4 |
| DATA8 | 48 | G5 |
| DATA9 | 47 | G6 |
| DATA10 | 21 | G7 |
| DATA11 | 1 | R3 |
| DATA12 | 2 | R4 |
| DATA13 | 42 | R5 |
| DATA14 | 41 | R6 |
| DATA15 | 40 | R7 |
| HSYNC | 46 | |
| VSYNC | 3 | |
| DE | 5 | |
| PCLK | 7 | |
| DISP (driver) | -1 (not used; backlight goes through EXIO2) | |
| LCD reset | -1 at the driver; the hardware line is **EXIO3** *(schematic)* | |

**Timings** (not published by Waveshare; these legacy values are proven on the device):
- PCLK 16 MHz, `pclk_active_neg = 1`
- HSYNC pulse/back/front = 4/8/8
- VSYNC pulse/back/front = 4/8/8

### Touch (GT911)
| Signal | Pin |
|---|---|
| SDA / SCL | GPIO8 / GPIO9 (shared I2C0 bus, 400 kHz, 4.7 kΩ pull-ups on board) |
| IRQ | GPIO4. The legacy code drives it **low as an output** during reset to select the GT911 I2C address (0x5D), then the driver uses it as is |
| RST | CH422G **EXIO1** |

### Other peripherals
| Function | Pins |
|---|---|
| TF card (SPI) | MOSI GPIO11, SCK GPIO12, MISO GPIO13, CS = CH422G **EXIO4** (active low) |
| RS485 | TXD GPIO15, RXD GPIO16 |
| CAN | TX GPIO20, RX GPIO19. **Shared with native USB** through the mux on EXIO5 |
| Native USB | D− GPIO19, D+ GPIO20 (when EXIO5 = low) |
| UART0 (CH343P USB-UART) | TX GPIO43, RX GPIO44. Used for flashing and logs |
| Sensor ADC header | GPIO6 *(schematic)* |
| Strapping pins in use | GPIO0, 3, 45, 46 are LCD lines. Do not attach anything else to them |
| Free GPIOs | effectively none. All are taken by the LCD, I2C, SD, RS485, CAN/USB, UART and the sensor header |

### 2a. External buzzer (sound alerts, FR-29)

The only spare, header-accessible GPIO is **GPIO6** on the **HY2.0 3P "Sensor AD" connector**. That connector carries 3V3, GND and GPIO6.

- **Check the connector's pin order** against the schematic (`datasheets/`) or with a multimeter before wiring.
- Waveshare's `04_Sensor_AD` example uses the same connector.

| Option | Part | Wiring | Firmware |
|---|---|---|---|
| **A (recommended)** | 3-pin **passive** buzzer module (piezo + NPN transistor, 3.3 V tolerant, commonly sold as "passive buzzer module KY-006 / 3-pin") | VCC→3V3, GND→GND, I/O→GPIO6 | LEDC PWM at about 2.7 kHz; different tones are possible |
| B | 3-pin **active** buzzer module, 3.3 V type | same | GPIO on/off (`CONFIG_TEA_BUZZER_ACTIVE=y`); check active-low (`CONFIG_TEA_BUZZER_ACTIVE_LOW`) |
| C | Bare piezo disc (no magnetic buzzer) | GPIO6 → 100 Ω → piezo → GND | LEDC PWM. Quieter, but needs no extra parts |

Rules:
- **Do not** connect a magnetic buzzer or a speaker directly to the GPIO. Their current draw is too high. Use a transistor module.
- A 3.3 V module is required. Many "5 V" active buzzers are too quiet at 3.3 V.
- The connector is HY2.0 (2.0 mm pitch). Use a HY2.0 3P to Dupont cable to reach the module pins.

Why the other pins won't work:
- GPIO15/16 go through the RS485 transceiver, and GPIO19/20 go through the USB/CAN mux.
- The CH422G spare outputs (EXIO0/6/7) are not brought out to any connector.
- There are no free I2S pins for an audio codec.

The tea timer needs **only the LCD, touch, I2C and Wi-Fi**, plus the optional buzzer on GPIO6. SD, RS485, CAN and the sensor header are unused. Keep EXIO4 (SD_CS) high so the SD card stays deselected.

## 3. CH422G IO expander

On I2C0, the CH422G is addressed by command rather than by a device address. Per the CH422G datasheet (`datasheets/CH422DS1_EN.pdf`), byte 1 is the command:
- `0x48` (7-bit **0x24**): **Set System Parameter**. Byte 2 is `[SLEEP]00[OD_EN]0[A_SCAN]0[IO_OE]`, so `0x01` turns IO0–IO7 into outputs.
- `0x70` (7-bit **0x38**): **Write IO7–IO0** output levels.

| EXIO bit | Signal | Meaning |
|---|---|---|
| 0 | — | not connected / unused |
| 1 | TP_RST | GT911 reset (active low) |
| 2 | DISP | backlight enable (1 = on) |
| 3 | LCD_RST | panel reset (active low) *(schematic)* |
| 4 | SD_CS | TF card chip select (active low) |
| 5 | USB_SEL | **0 = native USB on GPIO19/20, 1 = CAN** |
| 6, 7 | — | unused |

The bytes the legacy code writes to `0x38`, decoded:

| Byte | Bits set | Effect | Used in |
|---|---|---|---|
| `0x2C` | 2, 3, 5 | backlight on, LCD out of reset, **CAN mode**, touch **in reset**, SD selected | touch reset, step 1 |
| `0x2E` | 1, 2, 3, 5 | as above, touch released from reset | touch reset, step 2 (final state after init) |
| `0x1E` | 1, 2, 3, 4 | backlight on, all resets released, SD deselected, **USB mode** | `bl_on()` (not called by legacy) |
| `0x1A` | 1, 3, 4 | **backlight off**, USB mode | `bl_off()` |

**Rule for the new repo:** keep a shadow byte of the EXIO state and change bits with read-modify-write helpers, for example `board_exio_set(BIT_DISP, true)`. Do not use magic bytes. The legacy bytes are inconsistent: after init the board is in **CAN mode** (EXIO5 = 1), which disables the native USB port. Recommended default after init: `0b0001_1110` (`0x1E`). That gives touch out of reset, backlight on, LCD out of reset, SD deselected, and USB mode.

## 4. Flashing and debugging
- Use the **UART USB-C port (CH343P)** for `idf.py flash monitor`. Auto-reset works through DTR/RTS.
- If the port is not detected, or the native USB port does not enumerate: EXIO5 is high (CAN mode). Use the UART port, or set EXIO5 low in firmware.
- Manual download mode: hold **BOOT**, plug in or press RESET, then release BOOT.
- If the screen stays blank after flashing, press RESET or power-cycle (Waveshare FAQ).

## 5. Software versions (Waveshare)
- Waveshare examples target **ESP-IDF v5.5.2**. The legacy app was built with **v5.4.0**. Either works for this project; see decisions Q12.
- Their examples: `08_lvgl_v8_demo` uses **LVGL v8.4.0** (the same port as `reference/board_bringup`), and `09_lvgl_v9_demo` uses LVGL 9.x. This is a ready reference if you move to v9 (technical-spec §2).
- Download: <https://files.waveshare.com/wiki/ESP32-S3-Touch-LCD-4.3/ESP32-S3-Touch-LCD-4.3-Demo.zip>

## 6. Recommended sdkconfig (Waveshare, for maximum refresh rate)
Waveshare reports about 41 FPS on IDF 5.3 with:
```
CONFIG_FREERTOS_HZ=1000
CONFIG_ESP_DEFAULT_CPU_FREQ_MHZ_240=y
CONFIG_ESPTOOLPY_FLASHMODE_QIO=y
CONFIG_ESPTOOLPY_FLASHFREQ_120M=y        # must match PSRAM speed
CONFIG_SPIRAM_MODE_OCT=y
CONFIG_IDF_EXPERIMENTAL_FEATURES=y
CONFIG_SPIRAM_SPEED_120M=y               # experimental
CONFIG_SPIRAM_FETCH_INSTRUCTIONS=y
CONFIG_SPIRAM_RODATA=y
CONFIG_ESP32S3_DATA_CACHE_LINE_64B=y
CONFIG_COMPILER_OPTIMIZATION_PERF=y
CONFIG_LV_MEM_CUSTOM=y
CONFIG_LV_MEMCPY_MEMSET_STD=y
CONFIG_LV_ATTRIBUTE_FAST_MEM=y
```
**Project decision:**
- Start with the legacy **80 MHz flash/PSRAM** (stable, non-experimental), plus `CONFIG_SPIRAM_FETCH_INSTRUCTIONS=y` and `CONFIG_COMPILER_OPTIMIZATION_PERF=y`.
- This UI is mostly static and needs about 1 FPS of real updates, so 120 MHz is unnecessary.
- Move to 120 MHz only if display drift appears with Wi-Fi (§8).

## 7. LVGL port settings (from the legacy Kconfig and sdkconfig.defaults)

| Setting | Value |
|---|---|
| `CONFIG_EXAMPLE_LVGL_PORT_TASK_CORE` | 1 (Wi-Fi runs on core 0) |
| `CONFIG_EXAMPLE_LVGL_PORT_TASK_PRIORITY` | 2 |
| `CONFIG_EXAMPLE_LVGL_PORT_TASK_STACK_SIZE_KB` | 6 (raise to 8 if needed) |
| `CONFIG_EXAMPLE_LVGL_PORT_TICK` | 2 ms |
| `CONFIG_EXAMPLE_LVGL_PORT_AVOID_TEAR_ENABLE` | y, mode 3 (LCD double buffer + LVGL direct mode), rotation 0 |
| `CONFIG_EXAMPLE_LCD_RGB_BOUNCE_BUFFER_HEIGHT` | 10 |
| `CONFIG_LV_COLOR_SCREEN_TRANSP` | y |
| `CONFIG_LV_ATTRIBUTE_FAST_MEM_USE_IRAM` | y |
| `LV_COLOR_DEPTH` / `LV_COLOR_16_SWAP` | 16 / 0 |

## 8. Known caveats
- **Wi-Fi and RGB panel drift:** heavy PSRAM traffic, from Wi-Fi buffers or flash writes, can starve the RGB DMA and shift the image. Waveshare's page does not mention it, but it is a known ESP32-S3 RGB issue. Mitigations, in order:
  1. bounce buffer (already enabled)
  2. `CONFIG_SPIRAM_FETCH_INSTRUCTIONS` + `RODATA`
  3. `CONFIG_SPIRAM_TRY_ALLOCATE_WIFI_LWIP=n` if drift correlates with traffic
  4. lower PCLK to 14 MHz
  5. 120 MHz PSRAM (§6)

  Verify this in milestone M5 (AC-19).
- **NVS and flash writes** briefly disable the cache. With a bounce buffer and an IRAM-safe ISR this is fine. Writes happen only on user actions anyway (NFR-3).
- **Brightness:** the backlight is on/off only, so a "dim" feature would need a hardware change. Screen-off on idle is possible through EXIO2 (decisions Q9).
- **No RTC:** the time is lost on power cut until SNTP resyncs. This is why brew resume depends on SNTP (FR-14). An external I2C RTC (for example a PCF85063A or DS3231 module) could be added on the HY2.0 I2C header later.

## 9. Documents (in `datasheets/`)

| File | Content |
|---|---|
| `ESP32-S3-Touch-LCD-4.3-Sch.pdf` | Board schematic (3 pages) |
| `Esp32-s3-wroom-1_wroom-1u_datasheet_en.pdf` | Module datasheet |
| `ST7262.pdf` | LCD driver |
| `GT911_EN_Datasheet.pdf` | Touch controller |
| `CH422DS1_EN.pdf` | IO expander (command set in §6) |
| `PCF85063A.pdf` | RTC. Listed by Waveshare but **not fitted** on this board; kept for a possible external RTC |

Online:
- product page <https://www.waveshare.com/esp32-s3-touch-lcd-4.3.htm>
- docs <https://docs.waveshare.com/ESP32-S3-Touch-LCD-4.3>
- ESP32-S3 datasheet <https://documentation.espressif.com/esp32-s3_datasheet_en.pdf>
- ESP32-S3 TRM <https://documentation.espressif.com/esp32-s3_technical_reference_manual_en.pdf>
