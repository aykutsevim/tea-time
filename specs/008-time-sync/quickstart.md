# Quickstart & Device Verification Guide: Time Sync & Brew Resume (Slice 07)

**Feature**: `008-time-sync` | **Traceability**: `FR-14`–`FR-18`, `FR-32`, `FR-34`, `NFR-1`–`NFR-3`, `AC-8`, `AC-20`, `AC-22`, `AC-23`, `AC-26`–`AC-29`, `D8`, `D11`

## 1. Prerequisites, Font Generation & Build

1. Regenerate fonts if `tools/gen_fonts.mjs` was updated (produces `font_dmmono_16.c` and updates `components/ui/fonts/README.md`):
   ```powershell
   node tools/gen_fonts.mjs
   ```
2. Run host unit tests (including new `test_resume.c` boundaries, `AC-26`):
   ```powershell
   cmake -S components/brew_model/test -B build-host -G Ninja
   cmake --build build-host
   ctest --test-dir build-host --output-on-failure --verbose
   ```
3. Activate ESP-IDF 5.4.x, remove stale `sdkconfig` so `CONFIG_LWIP_SNTP_MAX_SERVERS=2` applies, build with zero warnings (`AC-27`), and flash on `COM7`:
   ```powershell
   $env:IDF_TOOLS_PATH='D:\Prog\Espressif'
   $env:PATH='D:\Prog\Espressif\tools\idf-python\3.11.2;'+$env:PATH
   . D:\esp-idf-v5.4\export.ps1
   if (Test-Path sdkconfig) { Remove-Item sdkconfig }
   idf.py build
   idf.py -p COM7 flash monitor
   ```

## 2. Device Verification Scenarios

### AC-28 & AC-29 — Boot Time & Zero Boot NVS Writes
- **Action**: Observe serial boot log on `COM7`.
- **Expected**:
  - `ui: first frame at <X> ms` total `< 2000 ms` (`AC-28`).
  - `settings` loads defaults or saved `tz`/`brew_start` with **0 NVS writes** at boot (`AC-29`).

### AC-20 & AC-8 — Unsynced Placeholders → SNTP Sync ≤ 30 s → Turkish Date/Clock
- **Action**:
  1. Immediately at boot (before Wi-Fi gets an IP), inspect the header: verify `"Saat senkronize edilmedi"`, `"--"`, `"--:--"`, and `"—"` in all 5 stage list time slots.
  2. Wait for Wi-Fi to connect to an internet-enabled router and watch the serial log and header.
  3. Query `http://<device-ip>/api/status` from a PC on the LAN.
- **Expected**:
  - Within `≤ 30 s` of `NET_EVENT_GOT_IP`, serial logs `time_sync: SNTP synced`, and the header updates to the exact local Turkish weekday, date (e.g., `28 Kasım 2026`), and 24-hour clock `HH:MM` with small `:SS` ticking cleanly at 1 Hz with zero missing glyphs (`AC-8`, `AC-20`).
  - Default time zone `<+03>-3` (Istanbul, `FR-17`) is applied with 0 boot NVS writes; `GET /api/status` returns `"time_synced": true` and `"now": "2026-11-28T...+03:00"` (full interactive web TZ editing for `AC-21` completes in Slice 08).

### D8 — Stage List Clock Times
- **Action**:
  1. With clock synced and IDLE, verify all 5 stage list clock slots show `"—"`.
  2. Tap **Demledim, başlat** and verify row 0 shows current `HH:MM` and rows 1–4 show `start + threshold` (`HH:MM`).
  3. Open Settings overlay, change `Taze` / `Tam dem`, tap **Kaydet**, and verify stage clock times update within 1 s.
  4. Tap **Sıfırla** and verify all 5 clock slots return to `"—"`.

### AC-22 — Synced Brew Survives Power Cut (Silent Resume) & Sıfırla Clears
- **Action**:
  1. With clock synced, tap **Demledim, başlat** — verify serial logs one `NVS write brew_start: <epoch>`.
  2. Let the brew run for ~5 min (or shorter 1–2 min intervals for quick check, plus 5 min full AC-22 check), then unplug USB power for ~2 min.
  3. Plug USB power back in and wait for Wi-Fi + SNTP sync.
  4. Verify elapsed time resumes at `≈ pre-outage + downtime` in the matching brew stage, with **NO beep** and **NO `"Çay hazır!"` toast** (`FR-32`).
  5. Tap **Sıfırla** — verify serial logs `NVS erase brew_start`, then power-cycle and confirm device boots cleanly to IDLE.

### AC-23 — Unsynced Brew Is Not Persisted or Resumed
- **Action**:
  1. Boot with router off / disconnected (clock unsynced, `--:--` shown).
  2. Tap **Demledim, başlat** — verify **0 NVS writes** in serial log and elapsed counts normally.
  3. Power-cycle the board (even with router back on so SNTP syncs).
- **Expected**: Device boots cleanly to IDLE and does NOT resume the unsynced brew; tapping **Sıfırla** on an unsynced brew also performs **0 NVS writes** (`AC-29`).

## 3. Results Log (2026-11-28)

- **Host tests (`AC-26`)**: **PASS** — `ctest` (`brew_model`, 46 tests, 0 failures; TDD red → green for `brew_resume_elapsed_s()` boundaries).
- **Firmware build (`AC-27`, `AC-30`)**: **PASS** — `idf.py build` 0 warnings (`tea_timer.bin` = `0x17f0b0` B, 75 % of 6 MB `ota_0` free; `CONFIG_LWIP_SNTP_MAX_SERVERS=2` active; unmodified LVGL 8.4.0 and `components/board/`).
- **Boot time (`AC-28`) & sync (`AC-20`, `FR-17`)**: **PASS** — `ui: first frame at 749 ms` (~`1.28 s` total); default TZ `<+03>-3` applied with 0 boot NVS writes; owner verified `< 30 s` SNTP sync, 1 Hz Turkish weekday/date + `HH:MM` / small `:SS` clock, and `/api/status` ISO-8601 `now`.
- **AC-22 (power-cut resume + silent alert + Sıfırla clear)**: **PASS** — owner verified synced brew resumes across power loss with `elapsed ≈ pre-outage + downtime` and no false alert sounds/toasts, and **Sıfırla** clears persistence across reboot.
- **AC-23 & AC-29 (unsynced brew 0 writes / no resume)**: **PASS** — owner verified unsynced brew runs offline with 0 NVS writes and boots cleanly to IDLE after reboot.
- **D8 (stage list clock times) & AC-8 (Turkish glyphs)**: **PASS** — owner verified live `HH:MM` stage times when running + synced, immediate recomputation on threshold edits, `"—"` when idle/unsynced, and clean Turkish glyphs.
