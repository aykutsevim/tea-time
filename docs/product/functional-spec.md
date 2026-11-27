# Functional Specification

Requirement IDs (`FR-x`) are referenced by the acceptance criteria in 06.

## 1. Scope

**In scope**
- A single main screen: brew timer, brew state (text, colour, image), current date and time, Wi-Fi status.
- Configurable stage intervals.
- Wi-Fi provisioning through a device hotspot (SoftAP and captive portal).
- Internet time sync (SNTP) with a time zone.
- A small web settings page, served by the device, for intervals, Wi-Fi and time zone.

**Out of scope**
- Analytics and shop pages, statistics, cloud backend, OTA (optional later, but the partition table should allow it: see technical-spec §8), multiple simultaneous brews, voice or music playback (only simple beeps, §7a).

## 2. Brew states

| ID | State | Entered when | Status text | Description text | Image |
|---|---|---|---|---|---|
| S0 | `IDLE` | Not running (boot, after Sıfırla) | Henüz demlenmedi | Şöyle güzel bir çay olsa da içsek. | `cay_demle` |
| S1 | `BREWING` | `0 ≤ elapsed < T_fresh` | Demleniyor... | Biraz sabır, güzel bir çay için beklenir. | `cay_acik` |
| S2 | `FRESH` | `T_fresh ≤ elapsed < T_perfect` | Taze! | Artık içilebilir, afiyet olsun. | `cay_standart` |
| S3 | `PERFECT` | `T_perfect ≤ elapsed < T_over` | Tam demini aldı! | Off şu çay var ya dünyalara bedel, afiyet olsun. | `cay_standart` |
| S4 | `OVER_STEEPED` | `T_over ≤ elapsed < T_spoiled` | Hâlâ güzel, içilir! | Taze değil ama hiç yoktan iyidir, iç bir tane daha. | `cay_standart` |
| S5 | `SPOILED` | `elapsed ≥ T_spoiled` | Artık İçme! | Zift gibi olmuştur, içip de mideni bozma. Yenisini mi demlesek? | `cay_zift` |

- **FR-1** The state is a pure function of `elapsed` and the four thresholds. Thresholds are measured from Start (cumulative, as in the legacy app).
- **FR-2** The texts above are the defaults. Keep them in one string table (`ui_strings.c`) so they are easy to change later. Editing texts at runtime is not required.
- **FR-3** Status colours: S0/S1 neutral, S2/S3 green, S4 amber, S5 red (exact tokens in ui-spec §3).

## 3. Configurable intervals

- **FR-4** The four thresholds are user-configurable:

| Key | Meaning | Default | Min | Max |
|---|---|---|---|---|
| `t_fresh` | Brewing → Fresh | 25 min | 1 min | 600 min |
| `t_perfect` | Fresh → Perfect | 40 min | | |
| `t_over` | Perfect → Over-steeped | 120 min | | |
| `t_spoiled` | Over-steeped → Spoiled | 180 min | | 1440 min |

- **FR-5** Validation: `t_fresh < t_perfect < t_over < t_spoiled`, all whole minutes inside the range. Reject invalid input with a clear message; do not save a partial set.
- **FR-6** Values persist in NVS and survive reboot and power loss. A "Restore defaults" action resets them.
- **FR-7** A change made while a brew is running applies immediately: the state is recomputed from the existing elapsed time. The timer does not restart.
- **FR-8** Where intervals are edited:
  - **Primary:** the device web page (§6), reachable on the LAN at `http://<device-ip>/` and from the hotspot during provisioning.
  - **Secondary (on-device):** a gear button on the main screen opens a settings overlay with four minute spinners (− / + buttons), Save and Cancel. This is part of the main page and is not a separate app page.

## 4. Brew timer

- **FR-9** **Başlat** (Start) starts a brew from 0. It is disabled while a brew runs.
- **FR-10** **Sıfırla** (Reset) stops the brew and returns to S0. It is disabled while idle. A confirmation is not required (the legacy app had none). See open question Q4.
- **FR-11** The elapsed time is shown as `Geçen süre: MM:SS` below 1 hour and `Geçen süre: H:MM:SS` from 1 hour. It updates at 1 Hz without visible jitter.
- **FR-12** Keep counting past `t_spoiled`; it does not auto-stop. Cap the display at 99:59:59.
- **FR-13** Show the stage progress: a bar or arc showing progress toward the **next** threshold, plus text such as `Taze olmasına 12 dk` ("12 min until Fresh"). In S5 it shows "—" (see 04).
- **FR-14 (persistence)** When the wall clock is valid (SNTP synced) at Start, save the start time as a Unix epoch in NVS. On boot, if an active start epoch exists and the clock becomes valid, resume the brew with `elapsed = now − start`. If the clock is not valid at Start, the brew runs on the monotonic timer and is **not** resumed after reboot. Clear the stored epoch on Sıfırla.

## 5. Date and time

- **FR-15** The main page shows the current local date and time, for example `27 Kasım 2026, Cuma` and `14:05` (24-hour clock), updated every second. Month and day names are in Turkish.
- **FR-16** Time comes from SNTP (`pool.ntp.org`, with `time.google.com` as fallback) after Wi-Fi connects. Resync every 1 h (the IDF default is acceptable).
- **FR-17** Time zone is configurable as a POSIX TZ string. Default `<+03>-3` (Europe/Istanbul, no DST). The web page offers a short list (Istanbul, London, Berlin, UTC) and a free-text field.
- **FR-18** Before the first sync, the clock area shows `--:--` and `Saat senkronize edilmedi` ("clock not synced"). The brew timer works without a synced clock.

## 6. Wi-Fi and hotspot provisioning

- **FR-19 First boot or no credentials**: the device starts a **SoftAP** with SSID `TeaTimer-XXXX` (last 2 MAC bytes), open or WPA2 with a password printed on screen (see Q2), and IP `192.168.4.1`. The main page shows a Wi-Fi banner: "Wi-Fi kurulumu: `TeaTimer-XXXX` ağına bağlanın". A **QR code** for joining the AP is optional (see Q3).
- **FR-20** A captive portal: a DNS server answers every name with `192.168.4.1`, so phones open the setup page automatically. The page lists scanned SSIDs plus a manual SSID field, a password field, and Save.
- **FR-21** After Save, the device tries STA mode (APSTA during the test). On success it stores the credentials in NVS, shows the new IP on the page and on screen, then turns the SoftAP off after about 30 s. On failure (wrong password, or no IP within 20 s) the page shows an error and the AP stays up.
- **FR-22** On later boots it connects in STA mode with the stored credentials and retries with backoff (1, 2, 4 … max 60 s). If it is not connected after **2 minutes**, it starts the SoftAP again in APSTA mode, so provisioning is possible while it keeps retrying.
- **FR-23** The user can re-enter provisioning on purpose: a long press (3 s) on the Wi-Fi status icon on the main screen, then a confirmation dialog. This forgets the credentials and starts the SoftAP.
- **FR-24** Status icon states: no Wi-Fi configured, connecting, connected (with IP on tap), AP/provisioning active.
- **FR-25** Wi-Fi or SNTP failures must never block or freeze the UI or the brew timer.

## 7. Web settings page (served by the device)

- **FR-26** Pages and endpoints are in technical-spec §7. The page is a single static HTML/JS file embedded in the firmware, under 20 KB, with no external CDN (it must work in AP mode without internet).
- **FR-27** Sections: Brew intervals (FR-4…7), Time zone (FR-17), Wi-Fi (current status, change network, forget), Device info (firmware version, IP, uptime, clock sync status).
- **FR-28** No authentication in v1 (LAN-only device). See Q5.

## 7a. Sound alerts (external buzzer)

The board has no buzzer or speaker. A small **external piezo buzzer** plugs into the HY2.0 3-pin "Sensor AD" header (GPIO6). Wiring is in hardware §2a.

- **FR-29** Play a beep pattern when the brew **enters** these states:

| Transition | Pattern | Meaning |
|---|---|---|
| → FRESH | 3 × short (150 ms on / 150 ms off), repeated every 10 s until acknowledged, max 1 min | "Tea is ready" (main alert) |
| → PERFECT | 2 × short, once | Perfect steep |
| → SPOILED | 1 × long (800 ms), once | Tea spoiled |
| Başlat pressed | 1 × very short click (40 ms) | Touch feedback (optional, Q14) |

- **FR-30** While the FRESH alert repeats, the screen shows a large "Çay hazır!" ("Tea is ready!") toast. Touching anywhere on the screen acknowledges it and stops the sound. Sıfırla also stops all sound.
- **FR-31** Sound can be switched on or off. Default: **on**. The setting is stored in NVS and appears in the on-device settings overlay and on the web page. A muted speaker icon in the header shows when sound is off.
- **FR-32** No sound plays on boot, on brew resume after reboot (FR-14), or when an interval change (FR-7) causes a jump over several states. In that last case, play only the pattern of the final state.
- **FR-33** If no buzzer is connected, everything else works normally. The firmware cannot detect the buzzer, and that is acceptable.
- **FR-34** Optional quiet hours: a time window (for example 23:00–07:00) when alerts are visual only. This applies only when the clock is synced. Default: off.

## 8. Non-functional

- **NFR-1** The UI stays responsive at all times: LVGL frame time under 33 ms, and no LVGL calls outside the LVGL lock.
- **NFR-2** Boot to first frame in under 2 s. Wi-Fi and SNTP run in the background.
- **NFR-3** NVS writes only on user action (Start, Reset, Save), never periodically, to protect flash wear.
- **NFR-4** Builds with zero warnings at `-Wall -Wextra` for app components.
- **NFR-5** The brew model is unit-testable on the host (no LVGL or IDF dependency).
