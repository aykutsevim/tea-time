# 07 — Open Questions

Each question has a **default** that the specs already follow. Implementation can proceed with the defaults; change the specs if the owner decides differently.

| # | Question | Default used in specs |
|---|---|---|
| Q1 | The request says *"connect to local Wi-Fi and set the timer from internet"*. Does this mean (a) set the **clock** from the internet (NTP), or also (b) control or configure the **brew timer remotely** over the network? | Both, within the LAN: NTP for the clock, plus a local web page and REST API for intervals and status. No cloud. |
| Q2 | Hotspot security: open AP or WPA2 with a password? | WPA2. The password is derived from the MAC (8 chars) and shown on screen in the banner. If it should be open, change FR-19. |
| Q3 | Show a QR code to join the hotspot? | Optional. Implement it if time allows (`LV_USE_QRCODE`, `WIFI:T:WPA;S:<ssid>;P:<pw>;;`). |
| Q4 | Should Sıfırla (Reset) ask for confirmation? | No (legacy behaviour). Consider it if accidental resets happen. |
| Q5 | Does the web page need a password? | No in v1 (LAN-only device). |
| Q6 | Keep the RDC Partner logo in the header? | Yes (legacy branding). Confirm the usage rights for the new repo. |
| Q7 | Should the existing thresholds (25/40/120/180 min) stay as defaults? They are long for steeping and look like "since brewed" freshness windows for Turkish *demlik* tea. | Yes, keep them as defaults. |
| Q8 | Sound alerts? | **Resolved: yes.** The board has no audio hardware, so an external passive buzzer module goes on the GPIO6 Sensor AD header (05 §2a, 02 §7a). Buy a 3.3 V passive buzzer module and a HY2.0 3P cable. |
| Q14 | Which states should beep, and should Başlat give a click? | FRESH (repeating until touched), PERFECT and SPOILED once; the Başlat click is off. |
| Q15 | Should the alert also go to a phone (push notification over Wi-Fi, for example ntfy.sh or Telegram)? This would help when you are out of earshot. | Not in v1. It would be a small `notify` module triggered on the same transitions. |
| Q9 | Screen sleep when idle? The backlight is on/off only (EXIO2), so dimming is not possible. | Out of scope for v1. The `board_exio_set(DISP)` helper makes screen-off easy to add later. |
| Q10 | LVGL 8.4 or migrate to 9.x? | 8.4 (03 §2). Waveshare's `09_lvgl_v9_demo` is a reference if you migrate later. |
| Q11 | Exact board model? | **Resolved:** Waveshare ESP32-S3-Touch-LCD-4.3, SKU 25948, module N16R8 (05 §1). Check that the physical unit is not the 4.3B/4.3C variant, which have a different pinout. |
| Q12 | ESP-IDF 5.4.x (legacy, proven) or 5.5.2 (Waveshare's current examples)? | 5.4.x. Either is fine because the tea timer does not use RS485, where Waveshare notes a 5.5.2 fix. |
| Q13 | The board has no RTC, so after a power cut the clock (and brew resume) waits for Wi-Fi and SNTP. Add an external I2C RTC module on the HY2.0 I2C header? | No for v1. The design keeps room for a `board_rtc` driver later (05 §8). |
