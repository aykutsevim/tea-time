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
| Q6 | Keep the RDC Partner logo in the header? | Yes (legacy branding). Confirm the usage rights for the new repo. |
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
That canvas holds two designs: **A · Porselen** (light, the `Main` artboard) and **B · Gece Ocağı** (dark).
The design was made independently of the written specs, and in a few places it disagrees with them. The original UI spec also referred to a palette section (§3) it did not have; the design is the palette source, now written down as `ui-spec §3`.

The product-level open questions (Q1–Q15) in §1 keep their defaults unchanged.

| # | Topic | Written spec says | Design A shows | **Default** | Affects |
|---|---|---|---|---|---|
| D0 | Which design | — | A (light) and B (dark) | **Design A · Porselen** (the `Main` artboard). B is out of scope for v1 | 03 |
| D1 | Start while brewing | FR-9 / AC-2: Başlat disabled while a brew runs | While running, the primary button becomes **"Taze demledim"** (restart from 0) next to Sıfırla | **Follow the spec**: Başlat disabled while running (keeps AC-2). Use the design's button styling; label idle button "Çayı demledim, başlat" | 03 |
| D2 | Header left | Q6: keep RDC Partner logo (`rdc_partner_s`, 225×40) | Status dot + wordmark "OFİS ÇAYI" | **Logo** in the header-left slot (Q6 default), followed by the state-coloured dot | 03 |
| D3 | Header right icons | Gear (FR-8), mute (FR-31 / ui-spec §5a), Wi-Fi with long press (FR-23), 56×56 hit areas | Only Wi-Fi icon + clock | **Add** gear, mute and Wi-Fi icons left of the clock, 56×56 hit areas (ui-spec §6) | 03 (gear/icons as placeholders), 04, 05, 06 |
| D4 | Colour palette | Tokens `text_primary`, `ok`, `warn`, `danger`, `card`, `muted` (referenced as a missing §3 in the original UI spec) | Per-state `bar` / `deep` / `soft` colours + neutrals | **Adopt the design palette** ([ui-spec §3.2](../design/ui-spec.md)); map `ok`→FRESH/PERFECT `deep`, `warn`→OVER `deep`, `danger`→SPOILED `deep`, `text_primary` `#1F1A17`, `muted` `#6F675F` | 03 |
| D5 | Fonts | Montserrat or Inter; sizes 20/28/32/48 | Inter (body) + Space Grotesk (numbers); sizes 12–17 body, 26 clock, 34 title, 56 elapsed | **Design fonts and sizes**: Inter 14/17 (+13 bold caps), Space Grotesk 26 and 56 (digits + `:` only for 56). Both are OFL. Keep ui-spec §4 glyph ranges and symbol merge | 03 |
| D6 | Elapsed format | FR-11 / AC-5: `MM:SS` below 1 h, `H:MM:SS` from 1 h; AC-1 idle shows `00:00` | Always `HH:MM:SS`; idle `--:--:--` | **Follow the spec** (FR-11, AC-1, AC-5) | 02, 03 |
| D7 | "Next" line text | ui-spec §2: "Taze olmasına N dk", "Tam demine N dk", "Bayatlamasına N dk", "Zift olmasına N dk", SPOILED "—"; N = ceil minutes, "1 dk'dan az" under 1 min | "Tazeliğini yitirmesine", `M:SS kaldı`, SPOILED "Zift olalı … oldu" | **Follow the spec** texts (ui-spec §2, AC-4) | 03 |
| D8 | Bottom stage timeline | Not in the original UI spec, but AC-9 mentions "the footer legend" | 5-segment timeline: per stage a bar, name, clock time it starts, "+N dk" / "şu an" | **Adopt the design's timeline** as the footer legend. Show clock times only when the clock is synced; otherwise show "+N dk" only | 03, 07 |
| D9 | Image backgrounds | PNGs are 200×200 with solid **white** background; assets README suggests `CF_TRUE_COLOR` (no alpha) on a white card | Images drawn at 196×196 inside a 240×240 circle filled with the state's `soft` colour | **Alpha-key** the white background in a reproducible script (`tools/`), convert to `CF_TRUE_COLOR_ALPHA`, show inside the coloured circle. Fallback if edges look bad: white circle | 03 |
| D10 | Chip label | Not in spec | Small pill above the title: BEKLEMEDE / DEMLENİYOR / TAZE / TAM DEMİNDE / BAYATLIYOR / İÇİLMEZ | **Adopt** (add to `ui_strings.c`) | 03 |
| D11 | Header centre | Not in spec (date/time "area" only) | Date centred (`27 Kasım 2026 Cuma`), clock `HH:MM` + small `:SS` on the right | **Adopt**: date centre, clock right. Not-synced: `--:--` + small "Saat senkronize edilmedi" in the date slot (FR-18) | 03, 07 |
| D12 | Image fade on change | Optional 300 ms fade | — | **Skip in 03**, add in 09 only if time allows | 03, 09 |

When a decision changes, update: this file → the affected slice prompts → (if already specified) the slice's `spec.md` via `/speckit-specify` or `/speckit-clarify`.
