# Acceptance Criteria

To test faster, set the intervals to **1 / 2 / 3 / 4 min** unless a test says otherwise.

## Brew timer
- [ ] **AC-1** On boot the screen shows IDLE: teapot image, "Henüz demlenmedi", Başlat enabled, Sıfırla disabled, elapsed `00:00`. (FR-9, FR-10)
- [ ] **AC-2** Başlat starts counting at 1 Hz. Başlat becomes disabled and Sıfırla enabled. (FR-9, FR-11)
- [ ] **AC-3** At each threshold (±1 s) the status text, description, status colour and image change exactly as in the functional-spec §2 table. (FR-1, FR-3)
- [ ] **AC-4** The progress bar and the "… N dk" label are correct in every state, and SPOILED shows "—". (FR-13)
- [ ] **AC-5** Elapsed changes format from `59:59` to `1:00:00`. (FR-11)
- [ ] **AC-6** Sıfırla returns to IDLE immediately, including the image and texts. (FR-10)
- [ ] **AC-7** The timer keeps counting past SPOILED. (FR-12)
- [ ] **AC-8** All Turkish characters (ş ğ ı İ ç ö ü â) render correctly, with no boxes. (ui-spec §4)

## Configuration
- [ ] **AC-9** Gear → overlay. Changing the values and pressing Kaydet updates the footer legend and survives a reboot. (FR-4, FR-6, FR-8)
- [ ] **AC-10** An invalid set (for example Taze ≥ Tam dem) disables Kaydet and shows an error. The web API returns 400 and nothing is saved. (FR-5)
- [ ] **AC-11** While brewing in FRESH, shortening `t_perfect` below the current elapsed time switches to PERFECT within 1 s without resetting the timer. (FR-7)
- [ ] **AC-12** Varsayılan or `POST /api/config/reset` restores 25/40/120/180. (FR-6)

## Wi-Fi and hotspot
- [ ] **AC-13** With empty NVS, the AP `TeaTimer-XXXX` appears and the banner is shown. A phone that joins it gets the captive page automatically (tested on Android and iOS). (FR-19, FR-20)
- [ ] **AC-14** Correct credentials: the device connects, the page and screen show the IP, the AP turns off after about 30 s, and the credentials survive a reboot. (FR-21)
- [ ] **AC-15** Wrong password: an error appears within 20 s and the AP stays available. (FR-21)
- [ ] **AC-16** Router off at boot: after 120 s the fallback AP appears while STA keeps retrying. When the router comes back, the device connects. (FR-22)
- [ ] **AC-17** A 3 s long press on the Wi-Fi icon, then confirm: the credentials are forgotten and the AP starts. (FR-23)
- [ ] **AC-18** While the network connects or fails, the brew timer and the UI never stall (no visible freeze longer than 100 ms). (FR-25, NFR-1)
- [ ] **AC-19** No visible display drift or flicker with Wi-Fi active for 30 min. (hardware §8)

## Time
- [ ] **AC-20** Before sync, the clock shows `--:--` and the not-synced hint. Within 30 s of getting an IP, it shows the correct local date and time in Turkish. (FR-15, FR-16, FR-18)
- [ ] **AC-21** Changing the TZ on the web page updates the displayed time immediately. (FR-17)
- [ ] **AC-22** Start a brew with the clock synced, power-cycle after 5 min, and the device resumes with elapsed ≈ 5 min plus the downtime once the clock is synced again. Reset clears this. (FR-14)
- [ ] **AC-23** A brew started without sync is not resumed after reboot, and nothing breaks. (FR-14)

## Web
- [ ] **AC-24** `http://<ip>/` loads on the LAN and over the AP without internet, with no external resources. (FR-26)
- [ ] **AC-25** All endpoints in technical-spec §4.5 behave as specified, and malformed JSON returns 400 without a crash. (FR-27)

## Quality
- [ ] **AC-26** `brew_model` host tests pass. (NFR-5)
- [ ] **AC-27** App components build with zero warnings at `-Wall -Wextra`. (NFR-4)
- [ ] **AC-28** Boot to first frame is under 2 s. (NFR-2)
- [ ] **AC-29** No NVS writes happen while idle or brewing (check with logs). (NFR-3)
- [ ] **AC-30** The LVGL library is unmodified, from the registry. No demo code is compiled.

## Sound (external buzzer on GPIO6)
- [ ] **AC-31** On entering FRESH, the buzzer plays 3 short beeps, repeated every 10 s, and the "Çay hazır!" toast shows. One touch stops both. Without a touch, it stops after 1 min. (FR-29, FR-30)
- [ ] **AC-32** PERFECT plays 2 beeps once, and SPOILED plays 1 long beep once. (FR-29)
- [ ] **AC-33** With sound off (toggled from the header icon, the overlay or the web page), no sound plays, the toast still appears, and the setting survives reboot. (FR-31)
- [ ] **AC-34** No beep on boot or on brew resume. An interval change that jumps over several states plays only the final state's pattern. (FR-32)
- [ ] **AC-35** With no buzzer connected, there are no errors and nothing else changes. `POST /api/buzzer/test` beeps when a buzzer is connected. (FR-33)
- [ ] **AC-36** Beeping does not stall the UI. The buzzer patterns are non-blocking. (NFR-1)
