# Decisions

Two kinds of decisions live here, each with the **default** the specs and slice prompts already follow:

- **§1 Open questions (Q1–Q15)** — product questions raised with the original specs. Implementation proceeds with the defaults; change the specs if the owner decides differently.
- **§2 Design decisions (D0–D12)** — places where the UI design (Design canvas) and the written specs disagree.

Change a default here *before* running the affected slice's `/speckit-specify`, then adjust that slice file.

## 1. Open questions

Each question has a **default** that the specs already follow. Implementation can proceed with the defaults; change the specs if the owner decides differently.

| # | Question | Default used in specs |
|---|---|---|
| Q1 | The request says *"connect to local Wi-Fi and set the timer from internet"*. Does this mean (a) set the **clock** from the internet (NTP), or also (b) control or configure the **brew timer remotely** over the network? | Both, within the LAN: NTP for the clock, plus a local web page and REST API for intervals and status. No cloud. |
| Q2 | Hotspot security: open AP or WPA2 with a password? | WPA2. The password is derived from the MAC (8 chars) and shown on screen in the banner. If it should be open, change FR-19. |
| Q3 | Show a QR code to join the hotspot? | Optional. Implement it if time allows (`LV_USE_QRCODE`, `WIFI:T:WPA;S:<ssid>;P:<pw>;;`). |
| Q4 | Should Sıfırla (Reset) ask for confirmation? | No (legacy behaviour). Consider it if accidental resets happen. |
| Q5 | Does the web page need a password? | No in v1 (LAN-only device). |
| Q6 | Keep the RDC Partner logo in the header? | **Resolved 2026-11-27: no logo on the device** (Design B has none; see D2). Usage rights only matter if it is reintroduced. |
| Q7 | Should the existing thresholds (25/40/120/180 min) stay as defaults? They are long for steeping and look like "since brewed" freshness windows for Turkish *demlik* tea. | Yes, keep them as defaults. |
| Q8 | Sound alerts? | **Resolved: yes.** The board has no audio hardware, so an external passive buzzer module goes on the GPIO6 Sensor AD header (hardware §2a, functional-spec §7a). Buy a 3.3 V passive buzzer module and a HY2.0 3P cable. |
| Q14 | Which states should beep, and should Başlat give a click? | FRESH (repeating until touched), PERFECT and SPOILED once; the Başlat click is off. |
| Q15 | Should the alert also go to a phone (push notification over Wi-Fi, for example ntfy.sh or Telegram)? This would help when you are out of earshot. | Not in v1. It would be a small `notify` module triggered on the same transitions. |
| Q9 | Screen sleep when idle? The backlight is on/off only (EXIO2), so dimming is not possible. | Out of scope for v1. The `board_exio_set(DISP)` helper makes screen-off easy to add later. |
| Q10 | LVGL 8.4 or migrate to 9.x? | 8.4 (technical-spec §2). Waveshare's `09_lvgl_v9_demo` is a reference if you migrate later. |
| Q11 | Exact board model? | **Resolved:** Waveshare ESP32-S3-Touch-LCD-4.3, SKU 25948, module N16R8 (hardware §1). Check that the physical unit is not the 4.3B/4.3C variant, which have a different pinout. |
| Q12 | ESP-IDF 5.4.x (legacy, proven) or 5.5.2 (Waveshare's current examples)? | 5.4.x. Either is fine because the tea timer does not use RS485, where Waveshare notes a 5.5.2 fix. |
| Q13 | The board has no RTC, so after a power cut the clock (and brew resume) waits for Wi-Fi and SNTP. Add an external I2C RTC module on the HY2.0 I2C header? | No for v1. The design keeps room for a `board_rtc` driver later (hardware §8). |

## 2. Design decisions

`docs/design/ui-spec.md §1` points to the Design canvas at
`https://claude.ai/code/artifact/e47e3c8d-fd0e-46bd-8792-d9b02ff9a0ba` ("Ofis Çay Zamanlayıcısı").
That canvas holds two designs: **A · Porselen** (light, the `Main` artboard) and **B · Gece Ocağı** (dark, the `B_Ekran` artboard). **Design B is the chosen design** (D0).
The design was made independently of the written specs, and in a few places it disagrees with them. The original UI spec also referred to a palette section (§3) it did not have; the design is the palette source, now written down as `ui-spec §3`.

The product-level open questions (Q1–Q15) in §1 keep their defaults unchanged.

| # | Topic | Written spec says | Design B shows | **Decision** | Affects |
|---|---|---|---|---|---|
| D0 | Which design | — | A (light) and B (dark) | **Design B · Gece Ocağı** (`B_Ekran` artboard), chosen by the owner on 2026-11-27 during slice 03 (was: Design A). A is no longer used | 03 |
| D1 | Start while brewing | FR-9 / AC-2: Başlat disabled while a brew runs | While running, the primary button becomes **"Taze demledim"** (restart from 0) next to Sıfırla | **Follow the spec**: start disabled while running (keeps AC-2). Both buttons always visible: idle → start enabled, Sıfırla disabled; running → the reverse. Idle label "Demledim, başlat" | 03 |
| D2 | Logo | Q6: keep RDC Partner logo | No logo | **No logo on the device** (owner decision; Q6 updated). `rdc_partner*.png` stay in `assets/images/` but are not built | 03 |
| D3 | Header icons | Gear (FR-8), mute (FR-31 / ui-spec §5a), Wi-Fi with long press (FR-23), 56×56 hit areas | Wi-Fi icon only, left of the clock | **Gear, sound and Wi-Fi** as three 56×56 touch areas left of the clock in the header row (owner decision) | 03 (inert), 04, 05, 06 |
| D4 | Colour palette | Tokens `text_primary`, `ok`, `warn`, `danger`, `card`, `muted` (referenced as a missing §3 in the original UI spec) | Dark background `#15110E`; per-state `bar` / `dim` / `text` / `halo` / button-text colours | **Adopt the Design B palette** (ui-spec §3); title and chip use the state `text` colour, SPOILED chip `#F0646B` with a warning icon | 03 |
| D5 | Fonts | Montserrat or Inter; sizes 20/28/32/48 | DM Sans (text) + DM Mono (numbers); title 31, body 15, clock 40, elapsed 46 | **DM Sans + DM Mono** at the design sizes (owner decision, ui-spec §3.3); static TTFs pinned in `tools/fonts/SOURCES.md` | 03 |
| D6 | Elapsed format | FR-11 / AC-5: `MM:SS` below 1 h, `H:MM:SS` from 1 h; AC-1 idle shows `00:00` | Always `HH:MM:SS`; idle `--:--:--` | **Follow the spec** (FR-11, AC-1, AC-5) | 02, 03 |
| D7 | "Next" line text | ui-spec §2: "Taze olmasına N dk", "Tam demine N dk", "Bayatlamasına N dk", "Zift olmasına N dk", SPOILED "—"; N = ceil minutes, "1 dk'dan az" under 1 min | "Tazeliğini yitirmesine", `M:SS kaldı`, SPOILED "Zift olalı … oldu" | **Follow the spec** texts (ui-spec §2, AC-4) | 03 |
| D8 | Stage display | Stage progress bar (FR-13); AC-9 mentions "the footer legend" | **Ring** of 5 arcs around the image (fill per stage, marker at the current position) + **list** of 5 rows (dot, name, offset, clock time) in the right column | **Adopt the ring and the list.** The ring replaces the separate stage bar (FR-13 progress); the list is the "footer legend". Clock times "—" until the clock is synced; current row shows "şimdi" | 03, 07 |
| D9 | Image backgrounds | PNGs are 200×200 with solid **white** background | Image 156×156 inside a 180 px dark "halo" circle | **Alpha-key** the white background (border flood fill, soft edge) and **downscale to 156×156** in `tools/gen_images.mjs`; drawn on the state `halo` colour | 03 |
| D10 | Chip label | Not in spec | Coloured caps text above the title (no pill): BEKLEMEDE / DEMLENİYOR / TAZE / TAM DEMİNDE / BAYATLIYOR / İÇİLMEZ | **Adopt** (text only, state `text` colour; warning icon in SPOILED) | 03 |
| D11 | Date / clock | Not in spec (date/time "area" only) | Weekday (small) + date on the left of the header row; large clock right | **Adopt**. Not synced: small "Saat senkronize edilmedi" in the weekday line, "--" as date, clock `--:--` (FR-18) | 03, 07 |
| D12 | Image fade on change | Optional 300 ms fade | — | **Skip in 03**, add in 09 only if time allows | 03, 09 |

When a decision changes, update: this file → the affected slice prompts → (if already specified) the slice's `spec.md` via `/speckit-specify` or `/speckit-clarify`.
