# Tea Timer — Handover Pack

This folder holds everything needed to rebuild the **Tea Timer** app from scratch on a clean repo with Claude Code.

The legacy app (`components/lvgl__lvgl/demos/tea_timer/` in this repo) is a lightly edited copy of the LVGL *widgets* demo. It sits inside the vendored LVGL component, reuses the demo's tabs, charts and colour picker, and hard-codes its brew timings. The new app keeps **only the main (Timer) page** and adds:

1. **Configurable brew-stage intervals**, stored in NVS.
2. **Wi-Fi provisioning by hotspot**: the device opens a SoftAP with a captive web page, the user enters local Wi-Fi credentials, and the device joins that network.
3. **Clock set from the internet** with SNTP.
4. **Current date and time** shown on the main page.

## Reading order

| # | File | What it covers |
|---|------|----------------|
| 1 | [01-legacy-analysis.md](01-legacy-analysis.md) | What the old code does, what to keep, and the bugs and quirks to leave behind |
| 2 | [02-functional-spec.md](02-functional-spec.md) | Product requirements: brew states, texts, images, timer behaviour, configuration, Wi-Fi, clock |
| 3 | [03-technical-spec.md](03-technical-spec.md) | Architecture, modules, tasks, NVS schema, HTTP API, build setup |
| 4 | [04-ui-spec.md](04-ui-spec.md) | 800×480 main-page layout, styles, fonts (with Turkish glyphs), UI states |
| 5 | [05-hardware.md](05-hardware.md) | Target device specs (Waveshare docs + schematic), full GPIO map, CH422G EXIO map, LCD timings, flashing, sdkconfig, caveats |
| 6 | [06-acceptance-criteria.md](06-acceptance-criteria.md) | Testable definition of done |
| 7 | [07-open-questions.md](07-open-questions.md) | Decisions to confirm with the product owner (the defaults are already chosen) |
| — | [CLAUDE.md.template](CLAUDE.md.template) | Drop into the new repo root as `CLAUDE.md` |

## Resources

```
handover/
├── datasheets/                 board schematic + ESP32-S3 module, ST7262, GT911, CH422G, PCF85063A datasheets
├── assets/
│   ├── README.md               image inventory, state→image map, conversion notes
│   ├── images/                 source PNGs (the source of truth for the new repo)
│   └── lvgl8_c_arrays/         ready-made LVGL v8 C arrays (use only if staying on LVGL 8.x)
└── reference/
    ├── legacy_app/             lv_tea_timer.c/.h — the old UI and logic, for reference only
    └── board_bringup/          working ESP-IDF display, touch and LVGL port code for this board
```

`reference/board_bringup/` is **known-good** code that drives this board's RGB panel, GT911 touch, CH422G expander and tear-free LVGL double buffering. Port it into the new repo's `components/board/` and do not rewrite it from scratch (see 03-technical-spec.md §3).

## How to start the new repo with Claude Code

1. Create the new repo. Copy `handover/` into it as `docs/handover/` and copy `CLAUDE.md.template` to `CLAUDE.md`.
2. Ask Claude Code to work through the milestones in **03-technical-spec.md §10** in order. Each milestone ends with something you can flash and check on the device.
3. Check each milestone against **06-acceptance-criteria.md**.

## Target summary

| Item | Value |
|------|-------|
| Board | Waveshare **ESP32-S3-Touch-LCD-4.3** (SKU 25948): https://docs.waveshare.com/ESP32-S3-Touch-LCD-4.3 |
| MCU | ESP32-S3-WROOM-1-**N16R8** (16 MB flash, 8 MB octal PSRAM). The legacy sdkconfig wrongly set 8 MB |
| Display / touch | 4.3" IPS 800×480 RGB565 (ST7262), GT911 capacitive touch, CH422G IO expander, on/off backlight |
| RTC | none on board. Time comes from SNTP |
| Framework | ESP-IDF 5.4.x (legacy used 5.4.0; Waveshare examples use 5.5.2, see 07 Q12) |
| GUI | LVGL 8.4.0 (the version the legacy code was proven on; see 03 §2 for the v9 option) |
| UI language | Turkish |
