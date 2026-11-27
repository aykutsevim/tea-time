# Datasheets

Downloaded 2026-11-27 from the Waveshare Resources page:
<https://docs.waveshare.com/ESP32-S3-Touch-LCD-4.3/Resources-And-Documents>

| File | Part | Notes |
|---|---|---|
| `ESP32-S3-Touch-LCD-4.3-Sch.pdf` | Board schematic | Source for the EXIO3 = LCD_RST and GPIO6 = sensor AD mappings, and for the absence of an RTC |
| `Esp32-s3-wroom-1_wroom-1u_datasheet_en.pdf` | ESP32-S3-WROOM-1 (N16R8) | |
| `ST7262.pdf` | LCD driver | RGB interface timing limits |
| `GT911_EN_Datasheet.pdf` | Touch controller | I2C address selection through INT during reset |
| `CH422DS1_EN.pdf` | IO expander | §6: command 0x48 sets system parameters; 0x70 writes IO7–IO0 |
| `PCF85063A.pdf` | RTC | Listed by Waveshare, but **not fitted** on this board |

Interpretation of these documents: [../05-hardware.md](../05-hardware.md).
