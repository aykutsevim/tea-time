# Quickstart & Device Verification Guide: Wi-Fi Provisioning (Slice 06)

**Feature**: `007-wifi-provisioning` | **Traceability**: `FR-19`–`FR-25`, `NFR-1`–`NFR-3`, `AC-8`, `AC-13`–`AC-19`, `AC-28`, `AC-29`

## 1. Prerequisites & Build

1. Activate ESP-IDF 5.4.x (PowerShell):
   ```powershell
   $env:IDF_TOOLS_PATH='D:\Prog\Espressif'
   $env:PATH='D:\Prog\Espressif\tools\idf-python\3.11.2;'+$env:PATH
   . D:\esp-idf-v5.4\export.ps1
   ```
2. Run host unit tests (verify `brew_model` stays green, `AC-26`):
   ```powershell
   cmake -S components/brew_model/test -B build-host -G Ninja
   cmake --build build-host
   ctest --test-dir build-host --output-on-failure
   ```
3. Build firmware with zero warnings (`AC-27`):
   ```powershell
   idf.py build
   ```
4. Erase NVS to simulate factory first boot, then flash & monitor on the CH343 UART port (e.g. `COM7`):
   ```powershell
   python -m esptool --chip esp32s3 -p COM7 erase_region 0x9000 0x6000
   idf.py -p COM7 flash monitor
   ```

## 2. Device Verification Scenarios

### AC-28 & AC-29 — Fast Boot & Zero Boot NVS Writes
- **Action**: Observe serial log after fresh flash / NVS erase.
- **Expected**:
  - `ui: first frame at <X> ms` is `< 2000 ms` total from boot (`AC-28`).
  - Zero NVS write log lines occur during boot, AP startup, or scanning (`AC-29`).

### AC-13 — First-Boot SoftAP, Banner, and Captive Portal (Android & iOS)
- **Action**:
  1. Check the main screen: muted Wi-Fi icon with `"AP"` badge and banner `"Wi-Fi kurulumu: TeaTimer-XXXX ağına bağlanın"` with 8-character password (and QR code). Tap `"Kapat"` to confirm Başlat/Sıfırla remain usable; tap the Wi-Fi icon to confirm the banner reopens.
  2. Join `TeaTimer-XXXX` using the printed password (or QR scan) on an **Android** phone, then repeat on an **iOS** phone.
- **Expected**:
  - Both phones automatically open the Turkish Wi-Fi setup page without internet access.
  - Nearby 2.4 GHz networks are listed; refresh button works; manual SSID and password inputs work; Turkish glyphs render cleanly (`AC-8`).

### AC-15 — Wrong Password Error & AP Stays Up
- **Action**: On the setup page, select your office Wi-Fi, enter an intentional wrong password, and tap **Kaydet**.
- **Expected**:
  - Within `≤ 20 s`, the setup page displays a clear Turkish error message (`"Şifre hatalı..."` or timeout error).
  - The hotspot `TeaTimer-XXXX` stays active; serial log shows **0 NVS writes**.

### AC-14 — Valid Credentials, IP Display, 30 s AP Shutdown, Reboot Persistence
- **Action**:
  1. Enter the correct office Wi-Fi password and tap **Kaydet**.
  2. Watch the phone page, the device screen, and the serial log.
  3. Tap the connected header Wi-Fi icon.
  4. Power-cycle the board.
- **Expected**:
  - Device connects, logs one NVS credential save, shows the new local IP on the setup page AND in a 3 s toast on screen, and switches the header icon to steady connected green.
  - Approximately 30 s after connecting, `captive_dns` stops and the `TeaTimer-XXXX` hotspot disappears.
  - Tapping the header Wi-Fi icon shows IP + SSID for 3 s.
  - After power-cycle, the device reconnects automatically without opening the hotspot.

### AC-16 — Router Off at Boot → Backoff → 120 s Fallback AP → Recovery
- **Action**:
  1. Power off the test router / phone hotspot (or move out of range) and reboot the board.
  2. Observe the blinking Wi-Fi icon, tap it (confirm SSID toast), and watch serial logs for backoff (`1, 2, 4, 8, 16, 32, 60 s`) and 0 NVS writes.
  3. Wait past 120 s.
  4. Turn the router back on.
- **Expected**:
  - At ~120 s, header switches to warning icon (`#F2B866`) and `TeaTimer-XXXX` fallback AP starts while STA retries continue; tapping the warning icon opens the provisioning banner.
  - When the router returns, the device connects automatically, header switches to connected, and the fallback AP turns off ~30 s later.

### AC-17 — 3-Second Long Press Forget & Confirmation
- **Action**:
  1. While connected (optionally with a brew running), hold the header Wi-Fi icon for 3 seconds.
  2. Tap **İptal** first — verify connection stays intact.
  3. Hold again for 3 seconds and tap **Unut**.
  4. Reboot the board.
- **Expected**:
  - At 3 s hold, Turkish confirmation dialog opens; **İptal** makes no change.
  - **Unut** logs NVS credential erase, disconnects, starts `TeaTimer-XXXX` AP + banner, switches header icon to muted + `"AP"`, and does NOT disturb a running brew.
  - After reboot, the device boots into `AP_PROVISIONING` with no saved credentials.

### AC-18 — Non-Blocking UI During Wi-Fi Activity (< 100 ms Stall)
- **Action**: Enable `CONFIG_TEA_UI_PERF_LOG=y` temporarily, start a brew, and trigger Wi-Fi scanning, connecting, failing, and repeated `/api/status` polls while observing the elapsed timer and tapping buttons.
- **Expected**:
  - Elapsed time ticks cleanly at 1 Hz; touch stays snappy.
  - Serial perf log shows `max_stall_ms < 100 ms`.

### AC-19 — 30-Minute Wi-Fi Traffic Soak (No Display Drift or Flicker)
- **Action**: With Wi-Fi connected, poll `http://<device-ip>/api/status` every 1 second for 30 minutes from a PC on the LAN:
  ```powershell
  $end = (Get-Date).AddMinutes(30)
  while ((Get-Date) -lt $end) {
      Invoke-RestMethod "http://<device-ip>/api/status" | Out-Null
      Start-Sleep -Seconds 1
  }
  ```
- **Expected**:
  - Zero visible horizontal shift, tearing, or flicker on the 800×480 RGB display throughout and after the 30-minute run. Record any `hardware.md §8` mitigation needed in `research.md`.

## 3. Results Log (2026-11-28)

- **Build & Host Tests (`AC-26`, `AC-27`, `AC-30`)**: **PASS** — `ctest` (`brew_model`, 42 tests, 0 failures); `idf.py build` 0 warnings (`tea_timer.bin` = `0x1779b0` B, 76 % of 6 MB `ota_0` free); unmodified LVGL 8.4.0 (`CONFIG_LV_USE_QRCODE=y`) and `components/board/`.
- **Boot & NVS Discipline (`AC-28`, `AC-29`)**: **PASS** — `ui: first frame at 742 ms` (~`1.27 s` total from power-on after NVS erase `0x9000` `0x6000`); `settings: no saved settings in NVS, using defaults (0 writes)`; `wifi_mgr: SoftAP active: SSID='TeaTimer-A015' pass='6HZJY483' IP=192.168.4.1`; `captive_dns` UDP/53 + `web` HTTP/80 on Core 0; warm initial scan completed with 8 unique SSIDs (zero panics after raising `CONFIG_ESP_SYSTEM_EVENT_TASK_STACK_SIZE=4096` and moving `sys_evt` scratch buffers off stack).
- **On-Device Functional Verification (`AC-8`, `AC-13`–`AC-19`)**: **PASS** — Owner verified first-boot banner + QR code + captive portal (`AC-13`), wrong-password rejection keeping AP up (`AC-15`), valid credential save + IP display + 30 s AP shutdown + reboot persistence (`AC-14`), backoff + fallback + recovery (`AC-16`), 3 s long-press forget confirmation (`AC-17`), responsive UI/timer (`AC-18`), clean Turkish glyphs (`AC-8`), and stable display with no drift or flicker (`AC-19`) on Waveshare ESP32-S3-Touch-LCD-4.3.
- **Drift Mitigation (`AC-19`, `hardware.md §8`)**: No extra mitigation beyond baseline (bounce buffer height 10 + `CONFIG_SPIRAM_FETCH_INSTRUCTIONS=y` + `CONFIG_SPIRAM_RODATA=y` + `CONFIG_SPIRAM_TRY_ALLOCATE_WIFI_LWIP=y` at 80 MHz PSRAM).
