# UI Specification (main page)

Display: **800 × 480**, landscape, RGB565, capacitive touch. One screen with no tabs. Settings and dialogs are modal overlays on top of it.

Visual source: the Design canvas https://claude.ai/code/artifact/e47e3c8d-fd0e-46bd-8792-d9b02ff9a0ba ("Ofis Çay Zamanlayıcısı", `Main` artboard = **Design A · Porselen**). Values were extracted from it on 2026-11-27. **The written values in this document are authoritative for implementation**; the canvas is only needed to see the look. Where the design and the written specs disagree, [decisions.md §2](../product/decisions.md) says which wins; the values below already include those defaults (marked **[D#]**).

## 1. Layout (800 × 480, landscape)

```
┌───────────────────────────────────────────────────────────────────────────────┐ y=0
│ [logo 225×40] ●        27 Kasım 2026 Cuma        [⚙][🔇][wifi]  14:05:32     │ header 56 px, bottom border 1 px
├───────────────────────────────────────────────────────────────────────────────┤ y=56
│  ╭──────────╮   ( ● DEMLENİYOR )                     chip                     │
│  │  image   │   Demleniyor...                         title 34 px bold         │
│  │ 196×196  │   Biraz sabır, güzel bir çay için...    desc 17 px               │ main: padding 20/28/0/28,
│  │ in 240 ø │   12:34   demlemeden beri               elapsed 56 px + 14 px    │ gap 32 px between image
│  │  circle  │   [▬▬▬───] Taze olmasına 13 dk          stage bar 96×6 + 14 px   │ column (240 w) and text
│  ╰──────────╯   [ ▶ Çayı demledim, başlat ][ Sıfırla ]  buttons 52 h, r=14     │ column (flex)
├───────────────────────────────────────────────────────────────────────────────┤
│ ▬▬▬▬▬▬▬  ▬▬▬▬▬▬▬  ▬▬▬▬▬▬▬  ▬▬▬▬▬▬▬  ▬▬▬▬▬▬▬     5 bars, 8 px high, r=4         │ footer: padding 18/28/20/28
│ Demleniyor 14:05 Taze 14:30 Tam demi 14:45 Hâlâ güzel 16:05 Zift 17:05        │ 5 equal columns, gap 10 px
│ şu an     +25 dk   +40 dk     +120 dk          +180 dk                        │ name 13 px, time 13 px, offset 12 px
└───────────────────────────────────────────────────────────────────────────────┘ y=480
```

### 1.1 Header (56 px, padding 0 28 px, border-bottom `#E4DFD8`)
- Left (200 px wide): **logo `img_logo` [D2]** + 10 px dot in the current state's `bar` colour.
- Centre: date, 15 px medium, `#4A423B`, e.g. `27 Kasım 2026 Cuma`. Not synced: small muted "Saat senkronize edilmedi" **[D11]**.
- Right: icons **gear, mute, Wi-Fi** (20 px glyphs, 56×56 hit areas) **[D3]**, then clock `HH:MM` (Space Grotesk 26 px semibold, tabular) + `:SS` (15 px, `#6F675F`). Not synced: `--:--`.

### 1.2 Main area
- Image column 240 px: circle 240×240 filled with state `soft`; image 196×196 centred **[D9]**.
- Text column (flex, gap 8 px, padding-top 6 px):
  - **Chip** **[D10]**: pill, padding 5×12, bg `soft`, 8 px dot in `bar`, label 12 px bold, letter-spacing 0.1em, colour `deep`.
  - **Title**: 34 px bold, `#1F1A17` (status colour per [D4] mapping).
  - **Description**: 17 px, line-height 1.4, `#4A423B`, wraps.
  - **Elapsed**: Space Grotesk 56 px semibold, tabular; format per FR-11 **[D6]**; colour `#1F1A17` running, `#A69C91` idle, SPOILED `deep`. Suffix "demlemeden beri" 14 px `#6F675F`.
  - **Next line**: 96×6 stage bar (track `#E4DFD8`, fill `bar`), hidden when idle; text 14 px `#4A423B` per §2 **[D7]**. Idle text: "Demleyince düğmeye dokun, gerisini ben takip ederim."
  - **Buttons** (bottom, gap 12 px, height 52, radius 14, 17 px semibold):
    - Primary "▶ Çayı demledim, başlat": bg state `deep`, white text; **disabled while running [D1]**.
    - Secondary "Sıfırla": 150 px wide, 1.5 px border `#CFC7BD`, transparent, text `#2A231E`; disabled while idle.
    - §6 asks for 180×56 buttons; the design's 52 px height still clears the 48 px touch minimum. Use 56 px height if layout allows.

### 1.3 Footer stage timeline [D8]
Five equal columns: Demleniyor, Taze, Tam demi, Hâlâ güzel, Zift. Each: 8 px bar (track `#E4DFD8`, fill = that stage's `bar`, width = progress inside that stage), name 13 px (bold + `deep` when current, `#2A231E` when done, `#6F675F` when future), the stage's start time `HH:MM` (13 px Space Grotesk; "—" when idle or clock not synced), and offset 12 px `#6F675F` ("şu an" when current, else "+N dk" from the configured thresholds).

## 2. UI states

Colour tokens (`text_primary`, `ok`, `warn`, `danger`, `muted`) are defined in §3.2.

| Brew state | Image | Status text colour | Progress bar | Next label | Başlat | Sıfırla |
|---|---|---|---|---|---|---|
| IDLE | `cay_demle` | `text_primary` | hidden | hidden | enabled | disabled |
| BREWING | `cay_acik` | `text_primary` | to `t_fresh` | "Taze olmasına N dk" | disabled | enabled |
| FRESH | `cay_standart` | `ok` | to `t_perfect` | "Tam demine N dk" | disabled | enabled |
| PERFECT | `cay_standart` | `ok` | to `t_over` | "Bayatlamasına N dk" | disabled | enabled |
| OVER_STEEPED | `cay_standart` | `warn` | to `t_spoiled` | "Zift olmasına N dk" | disabled | enabled |
| SPOILED | `cay_zift` | `danger` | full, `danger` | "—" | disabled | enabled |

- `N` = ceiling of the minutes remaining. Below 1 minute, show "1 dk'dan az" ("under 1 min").
- The image change can use a 300 ms fade (`lv_anim` on opacity). This is optional.

| Clock state | Date / time area |
|---|---|
| not synced | `--:--` plus a small muted "Saat senkronize edilmedi" |
| synced | `27 Kasım 2026, Cuma` / `14:05` |

| Wi-Fi state | Icon | Tap |
|---|---|---|
| no creds / AP active | `LV_SYMBOL_WIFI` muted plus a small "AP" badge | shows the banner info |
| connecting | `LV_SYMBOL_WIFI` blinking (1 Hz) | shows SSID |
| connected | `LV_SYMBOL_WIFI` `text_primary` | toast showing IP and SSID for 3 s |
| failed / fallback AP | `LV_SYMBOL_WARNING` `warn` | shows the banner info |

## 3. Palette, per-state values and type scale

### 3.1 Per-state values

| State | Chip | `bar` | `deep` | `soft` | Image |
|---|---|---|---|---|---|
| IDLE | BEKLEMEDE | `#A69C91` | `#5E554C` | `#ECE7E0` | `img_tea_idle` (cay_demle) |
| BREWING | DEMLENİYOR | `#D9952F` | `#8A5410` | `#F6E6CC` | `img_tea_brewing` (cay_acik) |
| FRESH | TAZE | `#D96A2B` | `#9A3F12` | `#F7DDCF` | `img_tea_ready` (cay_standart) |
| PERFECT | TAM DEMİNDE | `#C0262F` | `#9E1B24` | `#F5D5D3` | `img_tea_ready` |
| OVER_STEEPED | BAYATLIYOR | `#8A2A3B` | `#7A2233` | `#EBD5D8` | `img_tea_ready` |
| SPOILED | İÇİLMEZ | `#4A3029` | `#3D2A24` | `#E3DCD8` | `img_tea_spoiled` (cay_zift) |

Titles and descriptions: `docs/product/functional-spec.md §2` (identical in the design).

### 3.2 Neutral palette and spec token mapping

| Token | Hex | Use |
|---|---|---|
| `bg` | `#F5F3EF` | screen background |
| `card` | `#FFFFFF` | overlay and dialog cards |
| `text_primary` | `#1F1A17` | title, elapsed, clock |
| `text_secondary` | `#4A423B` | description, date, next line |
| `muted` | `#6F675F` | suffixes, offsets, `:SS` |
| `disabled` | `#A69C91` | idle elapsed |
| `line` | `#E4DFD8` | header border, bar tracks |
| `outline` | `#CFC7BD` | secondary button border |
| `text_button_secondary` | `#2A231E` | Sıfırla text |
| `ok` (Wi-Fi connected icon) | `#2F7D4F` | Wi-Fi icon when connected |

Spec tokens mapping **[D4]**: `ok` status → state `deep` (FRESH/PERFECT), `warn` → OVER `deep`, `danger` → SPOILED `deep`. For the Wi-Fi warning icon and the overlay error line use `#B4541A` (warn) and `#A32020` (danger) — check contrast ≥ 4.5:1 on `bg`.

### 3.3 Type scale [D5]

| Role | Font | Size | Weight | Glyphs |
|---|---|---|---|---|
| Caps labels (chip) | Inter | 13 (render 12–13) | Bold | full TR range |
| Small text, offsets, suffix, next line | Inter | 14 | Regular | full TR range |
| Date, body, buttons, description | Inter | 17 | Regular / SemiBold | full TR range + symbols |
| Title | Inter | 34 | Bold | full TR range |
| Header clock | Space Grotesk | 26 | SemiBold | `0-9 : -` |
| Elapsed | Space Grotesk | 56 | SemiBold | `0-9 : -` |

Glyph ranges and FontAwesome symbol merge: §4 (its Montserrat sizes are superseded by this table per D5). Prefer one weight per size to save flash (e.g. 17 SemiBold for buttons only if flash allows; otherwise Regular everywhere at 17).

## 4. Fonts (Turkish glyphs required)

Stock Montserrat in LVGL 8 does not include ş ğ ı İ ç ö ü Ş Ğ Ç Ö Ü â. Generate custom fonts with **lv_font_conv** (`npx lv_font_conv`) from Montserrat (OFL, the same family as legacy) or Inter:

- Ranges: `0x20-0x7E,0xB0,0xC2,0xC7,0xD6,0xDC,0xE2,0xE7,0xF6,0xFC,0x11E,0x11F,0x130,0x131,0x15E,0x15F,0x2014,0x2192`
- Symbols: merge FontAwesome `LV_SYMBOL_*` glyphs used (wifi, warning, settings, ok, close, plus, minus) with `--font FontAwesome5-Solid+Brands+Regular.woff --range 0xF1EB,0xF071,0xF013,0xF00C,0xF00D,0xF067,0xF068,0xF028,0xF026` (the last two are volume on and mute) (see the LVGL docs "Add new symbols").
- Sizes, bpp 4: **20** (body), **28** (time/header), **32** (status title), **48** (elapsed, digits and `:` only is enough: range `0x30-0x3A`).
- Output: `components/ui/fonts/font_tr_<size>.c`. Record the exact command line in `components/ui/fonts/README.md`.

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
- A full-width toast, 120 px high and centred vertically over the content, in the `ok` colour, with large white text: **"Çay hazır! 🫖"**. Use plain text if the emoji glyph is not in the font; do not add an emoji font.
- A transparent full-screen click catcher sits behind it. **Any touch** dismisses the toast and stops the buzzer, and that touch is not passed to the buttons underneath.
- The toast disappears on its own after 1 min (together with the repeat limit), and the status card stays in FRESH.
- The header shows `LV_SYMBOL_MUTE` in the muted colour when sound is off, next to the Wi-Fi icon. Tapping it toggles sound on or off.

## 6. Touch targets
Minimum 48×48 px. Buttons are 180×56. The header icons have 56×56 hit areas, even though the icon glyph is smaller.

## 7. Elements not in the design

Required by the specs but not drawn in the canvas: settings overlay (§5), "Çay hazır!" toast (§5a), Wi-Fi banner during provisioning (FR-19), Wi-Fi tap toast (§2), forget-Wi-Fi confirmation dialog (FR-23). Style them with the §3 tokens: overlay card 520×360, radius 14, bg `card`, backdrop `#000` at 50 % opacity.
