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
