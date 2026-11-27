# UI Specification (main page)

Display: **800 × 480**, landscape, RGB565, capacitive touch. One screen with no tabs. Settings and dialogs are modal overlays on top of it.

Visual source: the Design canvas https://claude.ai/code/artifact/e47e3c8d-fd0e-46bd-8792-d9b02ff9a0ba ("Ofis Çay Zamanlayıcısı"), artboard `B_Ekran` = **Design B · Gece Ocağı** (dark theme; chosen design, decisions D0). Values were extracted from it on 2026-11-27. **The written values in this document are authoritative for implementation**; the canvas is only needed to see the look. Where the design and the written specs disagree, [decisions.md §2](../product/decisions.md) says which wins; the values below already include those decisions (marked **[D#]**).

## 1. Layout (800 × 480, landscape, padding 24 px)

```
┌──────────────────────────────────────────────────────────────────────────────┐ y=0
│ ┌ left column 300 px ─────┐   ┌ right column 424 px (x 352..776) ─────────┐ │
│ │      ╭──── ring ────╮    │   │ Saat senkronize edilmedi   [⚙][🔊][wifi] --:-- │ header row
│ │    ╱  5 arcs, r 124  ╲   │   │ --                                         │ │ (y 24..86, line below)
│ │   │   ╭─ halo 180 ─╮  │  │   ├────────────────────────────────────────────┤ │
│ │   │   │  image 156 │  │  │   │ ⚠ DEMLENİYOR                     chip 12 b │ │
│ │   │   ╰────────────╯  │  │   │ Demleniyor...                    title 31 b│ │
│ │    ╲   ● marker      ╱   │   │ Biraz sabır, güzel bir çay için… desc 15   │ │
│ │      ╰──────────────╯    │   │ 12:34  demlemeden beri    elapsed mono 46  │ │
│ │                          │   │ Taze olmasına 13 dk             next 14    │ │
│ │ [▶ Demledim, başlat][Sıf]│   │ ● Demleniyor          şimdi   14:05        │ │ stage list
│ └──────────────────────────┘   │ ○ Taze                +25 dk  14:30        │ │ 5 rows × 25 px
│                                │ ○ Tam demi            +40 dk  14:45        │ │ gap 2, bottom 456
│                                │ ○ Hâlâ güzel          +120 dk 16:05        │ │
│                                │ ○ Zift                +180 dk 17:05        │ │
│                                └────────────────────────────────────────────┘ │
└──────────────────────────────────────────────────────────────────────────────┘ y=480
```

### 1.1 Left column (x 24..324, centred vertically)
- **Ring** 280×280 (box at x 34, y 63): 5 arcs on radius 124 (stroke 12), one per stage (BREWING…SPOILED), each 72° minus a 4 px gap, starting at 12 o'clock and going clockwise. Each arc has a track in the stage `dim` colour and a fill in the stage `bar` colour; fill = progress inside that stage (done 100 %, current = stage progress, future 0) **[D8]**. While running, a 22 px **marker** (dark centre `#15110E`, 4 px border in the current `bar`) sits on the ring at the overall position (stage index + stage progress) / 5.
- **Halo** 180 px circle centred in the ring, filled with the state `halo` colour; **image** 156×156 centred in it (keyed background) **[D9]**.
- **Buttons** below the ring (y 365, height 56, gap 10, total width 280): start (pill, radius 28, bg = state `bar`, text = state button-text colour, `LV_SYMBOL_PLAY` + "Demledim, başlat") 166 px wide, **Sıfırla** 104 px wide (outline `#4A3F37`, text `text_primary`). Both always visible; start disabled while running, Sıfırla disabled while idle **[D1]**.

### 1.2 Right column (x 352..776)
- **Header row** (y 24..86, 1 px line `line` below at y 86) **[D3, D11]**:
  - left, two lines: weekday (14 px `muted`) and date (17 px semibold `text_primary`). Not synced: weekday line shows "Saat senkronize edilmedi", date line "--".
  - right: **clock** DM Mono 40 (`text_primary`), right-aligned at x 776; `--:--` when not synced. Left of it, gap 10: **Wi-Fi**, **sound**, **gear** icons (20 px glyphs) in 56×56 touch areas, bottom-aligned with the clock (boxes y 30..86), order gear – sound – Wi-Fi from left to right.
- **Chip** (y 100): caps text 12 px bold, letter-spacing 2, state `text` colour; SPOILED: `#F0646B` with a warning icon before it **[D10]**.
- **Title**: 31 px bold, state `text` colour **[D4]**.
- **Description**: 15 px, line-height 1.38, `text_secondary`, wraps (max 2 lines in 424 px).
- **Elapsed**: DM Mono 46 medium; `text_primary` while running, `faint` when idle; format per FR-11 **[D6]**. Suffix "demlemeden beri" 14 px `muted`.
- **Next line**: 14 px `text_secondary`, texts per §2 **[D7]**; idle: "Demleyince düğmeye dokun, gerisini ben takip ederim."
- **Stage list** **[D8]** (bottom-aligned, ends at y 456): 5 rows of 25 px, gap 2, padding 0 10, radius 8. Per row: 10 px dot (2 px border in stage `bar`; filled when done or current), name 14 px (current: bold, stage `text`, row bg `row_hi`; done: `text_done`; future: `muted`), offset DM Mono 14 `muted` ("+N dk", or "şimdi" for the current stage), clock time DM Mono 14 right-aligned in 50 px (current `text_primary`, done `text_secondary`, future `muted`; "—" while the clock is not synced).

## 2. UI states

Colours are defined in §3 (Design B). "Status text colour" is the state `text` colour (§3.1); the stage progress is shown on the ring (§1.1), whose current arc fills toward the next threshold.

| Brew state | Image | Status text colour | Ring (current arc) | Next label | Başlat | Sıfırla |
|---|---|---|---|---|---|---|
| IDLE | `cay_demle` | IDLE `text` | all arcs empty, no marker | idle hint | enabled | disabled |
| BREWING | `cay_acik` | BREWING `text` | BREWING arc fills to `t_fresh` | "Taze olmasına N dk" | disabled | enabled |
| FRESH | `cay_standart` | FRESH `text` | FRESH arc fills to `t_perfect` | "Tam demine N dk" | disabled | enabled |
| PERFECT | `cay_standart` | PERFECT `text` | PERFECT arc fills to `t_over` | "Bayatlamasına N dk" | disabled | enabled |
| OVER_STEEPED | `cay_standart` | OVER_STEEPED `text` | OVER arc fills to `t_spoiled` | "Zift olmasına N dk" | disabled | enabled |
| SPOILED | `cay_zift` | `danger` chip + warning icon, SPOILED `text` title | all arcs full | "—" | disabled | enabled |

- `N` = ceiling of the minutes remaining. Below 1 minute, show "1 dk'dan az" ("under 1 min").
- The image change can use a 300 ms fade (`lv_anim` on opacity). This is optional.

| Clock state | Date / time area |
|---|---|
| not synced | weekday line "Saat senkronize edilmedi" (`muted`), date line `--`, clock `--:--` |
| synced | weekday line `Cuma`, date line `27 Kasım 2026`, clock `14:05` (§1.2) |

| Wi-Fi state | Icon | Tap |
|---|---|---|
| no creds / AP active | `LV_SYMBOL_WIFI` muted plus a small "AP" badge | shows the banner info |
| connecting | `LV_SYMBOL_WIFI` blinking (1 Hz) | shows SSID |
| connected | `LV_SYMBOL_WIFI` `text_primary` | toast showing IP and SSID for 3 s |
| failed / fallback AP | `LV_SYMBOL_WARNING` `warn` | shows the banner info |

## 3. Palette, per-state values and type scale

### 3.1 Per-state values (Design B)

| State | Chip | `bar` (arc fill, start button, marker, list dot) | `dim` (arc track) | `text` (chip, title, current list name) | `halo` (image circle) | Button text | Image |
|---|---|---|---|---|---|---|---|
| IDLE | BEKLEMEDE | `#8C8178` | `#2C2622` | `#E6DCD2` | `#211B17` | `#15110E` | `img_tea_idle` (cay_demle) |
| BREWING | DEMLENİYOR | `#E9A64A` | `#3B2C1C` | `#F2B866` | `#2A2017` | `#15110E` | `img_tea_brewing` (cay_acik) |
| FRESH | TAZE | `#F07F3C` | `#3C2519` | `#F6955A` | `#2B1C15` | `#15110E` | `img_tea_ready` (cay_standart) |
| PERFECT | TAM DEMİNDE | `#E8414A` | `#3A1C1D` | `#F0646B` | `#2B1617` | `#15110E` | `img_tea_ready` |
| OVER_STEEPED | BAYATLIYOR | `#B8485C` | `#321D22` | `#E07D90` | `#26171B` | `#FFFFFF` | `img_tea_ready` |
| SPOILED | İÇİLMEZ | `#8C7A70` | `#2B2522` | `#F3ECE4` | `#3A1D1F` | `#15110E` | `img_tea_spoiled` (cay_zift) |

SPOILED chip colour is `#F0646B` (with a warning icon), not its `text`. Titles and descriptions: `docs/product/functional-spec.md §2` (identical in the design).

### 3.2 Neutral palette and spec token mapping

| Token | Hex | Use |
|---|---|---|
| `bg` | `#15110E` | screen background, marker centre |
| `card` | `#211B17` | overlay and dialog cards (slices 04+) |
| `text_primary` | `#F3ECE4` | clock, elapsed (running), current list time, Sıfırla text |
| `text_secondary` | `#C9BDB1` | description, next line, done list time |
| `text_done` | `#E6DCD2` | done list names |
| `muted` | `#A89C90` | weekday, suffix, offsets, future list items, idle icons |
| `faint` | `#6E635A` | idle elapsed, disabled button text |
| `line` | `#2E2621` | header separator |
| `outline` | `#4A3F37` | Sıfırla border, disabled start background |
| `row_hi` | `#2A221D` | current list row background |
| `ok` | `#7FC79A` | Wi-Fi connected icon |
| `warn` | `#F2B866` | Wi-Fi failed / fallback icon |
| `danger` | `#F0646B` | SPOILED chip and icon, overlay error line |

Spec tokens mapping **[D4]**: the status text colour is the state `text` colour (§3.1); `ok` / `warn` / `danger` above are used for icons and errors. Contrast of every text colour on `bg` is ≥ 4.5:1 except `faint` (used only for idle/disabled values, ≥ 3:1).

### 3.3 Type scale [D5]

| Role | Font | Size | Weight | Glyphs |
|---|---|---|---|---|
| Chip | DM Sans | 12 | Bold | Turkish range |
| Weekday, suffix, next line, list names | DM Sans | 14 | Regular | Turkish range |
| Current list name | DM Sans | 14 | Bold | Turkish range |
| Description | DM Sans | 15 | Regular | Turkish range |
| Date, buttons | DM Sans | 17 | SemiBold | Turkish range + `LV_SYMBOL_PLAY` |
| Title | DM Sans | 31 | Bold | Turkish range |
| List offsets and times | DM Mono | 14 | Medium | Turkish range (for "şimdi", "dk", "—") |
| Header clock | DM Mono | 40 | Medium | space, `-`, `0-9`, `:` |
| Elapsed | DM Mono | 46 | Medium | space, `-`, `0-9`, `:` |
| Header icons, SPOILED warning | FontAwesome 5 | 20 | — | settings, wifi, warning, volume, mute |

Glyph ranges and FontAwesome symbol merge: §4. Sources pinned in `tools/fonts/SOURCES.md`. Design differences kept small: chip 12 (design 12), buttons 17 (design 16), list offsets 14 (design 13) — one font per role.

## 4. Fonts (Turkish glyphs required)

Stock Montserrat in LVGL 8 does not include ş ğ ı İ ç ö ü Ş Ğ Ç Ö Ü â. Generate custom fonts with **lv_font_conv** (`npx lv_font_conv`). Families, sizes and weights: §3.3 (DM Sans + DM Mono, decision D5); the generator is `tools/gen_fonts.mjs`:

- Ranges: `0x20-0x7E,0xB0,0xC2,0xC7,0xD6,0xDC,0xE2,0xE7,0xF6,0xFC,0x11E,0x11F,0x130,0x131,0x15E,0x15F,0x2014,0x2192`
- Symbols: merge FontAwesome `LV_SYMBOL_*` glyphs used (wifi, warning, settings, ok, close, plus, minus) with `--font FontAwesome5-Solid+Brands+Regular.woff --range 0xF1EB,0xF071,0xF013,0xF00C,0xF00D,0xF067,0xF068,0xF028,0xF026` (the last two are volume on and mute) (see the LVGL docs "Add new symbols").
- Sizes and weights: §3.3; bpp 4; clock and elapsed fonts need only space, `-`, `0-9`, `:`.
- Output: `components/ui/fonts/<symbol>.c`; the exact command lines are recorded in `components/ui/fonts/README.md`.

## 5. Interval settings overlay (on-device, FR-8)

```
┌──────────────── Demleme Süreleri ────────────────┐
│ Taze           [ − ]   25 dk   [ + ]             │
│ Tam dem        [ − ]   40 dk   [ + ]             │
│ Fazla demli    [ − ]  120 dk   [ + ]             │
│ Zift           [ − ]  180 dk   [ + ]             │
│                                                  │
│ (error line, danger colour, if invalid)          │
│ Sesli uyarı    [ on/off switch ]   [Test]        │
│ [Varsayılan]            [İptal]   [Kaydet]       │
└──────────────────────────────────────────────────┘
```
- Step 1 minute per tap, auto-repeat on long press (LVGL `LV_EVENT_LONG_PRESSED_REPEAT`) with a 5-minute step after 2 s.
- Kaydet (Save) is disabled while the set is invalid (FR-5).
- Modal: semi-transparent dark backdrop, card 520×360, centred.

## 5a. "Tea ready" alert (FR-30)
- A full-width toast, 120 px high and centred vertically over the content, in the FRESH `bar` colour (`#F07F3C`), with large `bg`-coloured text: **"Çay hazır! 🫖"**. Use plain text if the emoji glyph is not in the font; do not add an emoji font.
- A transparent full-screen click catcher sits behind it. **Any touch** dismisses the toast and stops the buzzer, and that touch is not passed to the buttons underneath.
- The toast disappears on its own after 1 min (together with the repeat limit), and the status card stays in FRESH.
- The header shows `LV_SYMBOL_MUTE` in the muted colour when sound is off, next to the Wi-Fi icon. Tapping it toggles sound on or off.

## 6. Touch targets
Minimum 48×48 px. Main buttons are 56 px high (start 166 px, Sıfırla 104 px wide in the 280 px left column — §1.1). The header icons have 56×56 hit areas, even though the icon glyph is smaller.

## 7. Elements not in the design

Required by the specs but not drawn in the canvas: settings overlay (§5), "Çay hazır!" toast (§5a), Wi-Fi banner during provisioning (FR-19), Wi-Fi tap toast (§2), forget-Wi-Fi confirmation dialog (FR-23). Style them with the §3 tokens: overlay card 520×360, radius 14, bg `card`, backdrop `#000` at 50 % opacity.
