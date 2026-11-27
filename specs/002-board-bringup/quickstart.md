# Quickstart: Validate board bring-up

## Prerequisites

- ESP-IDF 5.4.x installed and exported (`idf.py --version` prints v5.4.x).
- Waveshare ESP32-S3-Touch-LCD-4.3 (SKU 25948, N16R8), USB-C cable on the port marked **UART**; a second cable for the native USB port (check §4).
- Serial port name (Windows: `COMx` from Device Manager).

## 1. Build

```powershell
idf.py set-target esp32s3     # first time only
idf.py build
```

Expected: build succeeds; no warnings from `main/` or `components/board/` (search the log for `warning:` in those paths → none). (FR-011, AC-27 baseline)

## 2. Flash, boot time, identity

```powershell
idf.py -p COMx flash monitor
```

Expected in the log (printed by the app; the bootloader runs at WARN level to save boot time, so its own flash/partition lines are hidden):
- `main: flash size: 16 MB` and one `main: partition …` line each for `nvs`, `otadata`, `phy_init`, `ota_0`, `ota_1`, `storage`, matching [data-model.md](data-model.md) PartitionLayout (FR-010, SC-005). Cross-check offline with `idf.py partition-table`.
- `board: EXIO state 0x1E` (contract G1).
- `main: board_init done at N ms` with N < 1000 (contract G2).
- `main: first frame at N ms` with N well under 2000 (FR-001, FR-014).
- Screen: "Tea Timer" + version `0.1.0`.

Power-cycle 10 times with a stopwatch from plugging in to the first visible frame: all < 2 s (SC-001, AC-28). Optional: one more cycle powered from a USB power bank with no computer attached — the screen still comes up.

## 3. Display and touch

1. Watch the static screen for 5 minutes: no flicker, tearing, drift (FR-002).
2. Drag a finger continuously for 1 minute: the coordinate readout follows, no tearing (SC-002).
3. Touch the four corners and the centre: readout within 20 px of (0,0), (799,0), (0,479), (799,479), (400,240) (FR-003, SC-003).
4. Tap **Backlight test**: screen goes dark, returns after ~3 s with content intact (FR-005).

## 4. USB ports

1. Flashing and monitor in §2 used the UART port with automatic reset (FR-007).
2. Flash once more over the UART port while the native USB-C port is also plugged into the PC: flashing succeeds and is not disturbed (spec edge case).
3. With the firmware running, unplug and replug the native USB-C port: a USB device appears (Windows: "USB JTAG/serial debug unit" / new COM port). Repeat 3 times (FR-006, SC-005).

## 5. Portability and dependencies

1. `git clone <repo> tea-time-check && cd tea-time-check && idf.py build` in a clean folder: succeeds without edits, zero app warnings, < 15 min (FR-008, SC-004). The clean-folder build is the automated stand-in; a build on a second PC remains a manual check and is recorded as open until done.
2. `dependencies.lock`: contains `lvgl/lvgl` 8.4.x and `espressif/esp_lcd_touch_gt911` 1.x, and no absolute paths (search for `:\` and `/Users/`, `/home/`) (AC-30, SC-006).
3. `managed_components/lvgl__lvgl/` is not modified (`git status` clean — it is ignored and regenerated), and `grep -r lv_demo build/*.map` finds nothing (FR-009, AC-30).

## 6. Record results

Append a "## Results (date)" table to this file: each check, PASS/FAIL, measured boot times, photos of the placeholder screen if useful.

## Results (2026-11-27)

Board: ESP32-S3 (QFN56) rev v0.2, 8 MB octal PSRAM, MAC d8:3b:da:70:a0:14. ESP-IDF v5.4.5. UART port COM7 (CH343), native port COM5 (USB-Serial/JTAG).
Firmware: commit `c942e41` (step 2). Step 1 (`61480bc`) was flashed and checked first.

| # | Check | Result | Evidence |
|---|---|---|---|
| §1 | Build, zero warnings in `main/` + `components/board/` | PASS | `idf.py build` (also after `fullclean`); 0 app warnings |
| §2 | Flash size 16 MB + 6 partitions logged by the app | PASS | `main: flash size: 16 MB`, nvs/otadata/phy_init/ota_0/ota_1/storage at the data-model offsets |
| §2 | EXIO end state | PASS | `board: EXIO state 0x1E` |
| §2 | `board_init` < 1 s after app start (G2) | PASS | 575 ms |
| §2 | First frame (app clock) | PASS | 649 ms after app start; ROM+bootloader ≈ 0.35 s before that → ≈ 1.0 s from power-on |
| §2 | 10 power cycles with a stopwatch < 2 s (SC-001) | OPEN | not timed with a stopwatch; log-based estimate ≈ 1.0 s |
| §2 | Power-bank boot (optional edge case) | OPEN | not done |
| §2 | Screen shows "Tea Timer" + "v0.1.0" | PASS | confirmed by the user |
| §3.1–3.2 | Stable picture, no flicker/tearing, drag follows | PASS | user visual check (duration not timed) |
| §3.3 | Corners + centre within 20 px | PASS | user check |
| §3.4 | Backlight test: off, back on after ~3 s | PASS | user check after step 2 |
| §4.1 | Flash over UART with auto reset | PASS | 4 flashes over COM7 |
| §4.2 | Flash over UART while native port is connected | **FAIL → known limitation** | esptool: `Failed to connect to ESP32-S3: No serial data received` (repeatable). Flashing over the native port (COM5) works. Documented in `CLAUDE.md` and `components/board/README.md`; root cause not investigated (decision: document) |
| §4.3 | Native port detected 3/3 replugs (SC-005) | PASS | Windows: "USB JTAG/serial debug unit", VID 303A PID 1001; user replugged 3 times |
| §5.1 | Clean-clone build (SC-004) | PASS (stand-in) | clone of `002-board-bringup` in `D:\tt-cc`: exit 0, 0.8 min (IDF caches warm), 0 app warnings, 0 tracked changes. A build on a second PC remains OPEN |
| §5.2 | Lock file: LVGL 8.4.0, GT911 1.2.1, no absolute paths | PASS | `dependencies.lock` |
| §5.3 | No demo code linked | PASS | 0 `lv_demo` symbols in `build/tea_timer.map` |

Deviations from the plan found during implementation:
- `esp_lcd_touch_get_coordinates()` is deprecated in `esp_lcd_touch` 1.2 → replaced by `esp_lcd_touch_get_data()` in `lvgl_port.c` (minimal warning fix, T014).
- GT911 driver 1.2 sets `scl_speed_hz`, which the legacy I2C path rejects (touch init failed on the first flash) → cleared in `board_lcd.c`.
- `lv_refr_now()` from `app_main` deadlocks with this port (flush waits for a vsync notification addressed to the LVGL task) → first-frame time is logged from an `LV_EVENT_DRAW_POST_END` handler instead (T017).
- The EXIO start state is `0x1C` (USB mode and SD deselected from the start) rather than the legacy intermediate `0x2C`; T031 and T035 collapsed into one sequence.
- Windows path length: a clone inside the deep scratchpad path fails to build (ninja cannot create files); use a short path.
