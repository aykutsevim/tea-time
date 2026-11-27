# UI design reference — main screen (Design A · Porselen)

Extracted on 2026-11-27 from the `Main` artboard of the Design canvas linked in `handover/04-ui-spec.md §1`
(`https://claude.ai/code/artifact/e47e3c8d-fd0e-46bd-8792-d9b02ff9a0ba`). This page is the implementable summary; open the canvas for the visual.
Where the design and the written specs disagree, [decisions.md](decisions.md) says which one wins. The values below already include those defaults (marked **[D#]**).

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

### Header (56 px, padding 0 28 px, border-bottom `#E4DFD8`)
- Left (200 px wide): **logo `img_logo` [D2]** + 10 px dot in the current state's `bar` colour.
- Centre: date, 15 px medium, `#4A423B`, e.g. `27 Kasım 2026 Cuma`. Not synced: small muted "Saat senkronize edilmedi" **[D11]**.
- Right: icons **gear, mute, Wi-Fi** (20 px glyphs, 56×56 hit areas) **[D3]**, then clock `HH:MM` (Space Grotesk 26 px semibold, tabular) + `:SS` (15 px, `#6F675F`). Not synced: `--:--`.

### Main area
- Image column 240 px: circle 240×240 filled with state `soft`; image 196×196 centred **[D9]**.
- Text column (flex, gap 8 px, padding-top 6 px):
  - **Chip** **[D10]**: pill, padding 5×12, bg `soft`, 8 px dot in `bar`, label 12 px bold, letter-spacing 0.1em, colour `deep`.
  - **Title**: 34 px bold, `#1F1A17` (status colour per [D4] mapping).
  - **Description**: 17 px, line-height 1.4, `#4A423B`, wraps.
  - **Elapsed**: Space Grotesk 56 px semibold, tabular; format per FR-11 **[D6]**; colour `#1F1A17` running, `#A69C91` idle, SPOILED `deep`. Suffix "demlemeden beri" 14 px `#6F675F`.
  - **Next line**: 96×6 stage bar (track `#E4DFD8`, fill `bar`), hidden when idle; text 14 px `#4A423B` per 04 §2 **[D7]**. Idle text: "Demleyince düğmeye dokun, gerisini ben takip ederim."
  - **Buttons** (bottom, gap 12 px, height 52, radius 14, 17 px semibold):
    - Primary "▶ Çayı demledim, başlat": bg state `deep`, white text; **disabled while running [D1]**.
    - Secondary "Sıfırla": 150 px wide, 1.5 px border `#CFC7BD`, transparent, text `#2A231E`; disabled while idle.
    - 04 §6 asks for 180×56 buttons; the design's 52 px height still clears the 48 px touch minimum. Use 56 px height if layout allows.

### Footer stage timeline [D8]
Five equal columns: Demleniyor, Taze, Tam demi, Hâlâ güzel, Zift. Each: 8 px bar (track `#E4DFD8`, fill = that stage's `bar`, width = progress inside that stage), name 13 px (bold + `deep` when current, `#2A231E` when done, `#6F675F` when future), the stage's start time `HH:MM` (13 px Space Grotesk; "—" when idle or clock not synced), and offset 12 px `#6F675F` ("şu an" when current, else "+N dk" from the configured thresholds).

## 2. Per-state values

| State | Chip | `bar` | `deep` | `soft` | Image |
|---|---|---|---|---|---|
| IDLE | BEKLEMEDE | `#A69C91` | `#5E554C` | `#ECE7E0` | `img_tea_idle` (cay_demle) |
| BREWING | DEMLENİYOR | `#D9952F` | `#8A5410` | `#F6E6CC` | `img_tea_brewing` (cay_acik) |
| FRESH | TAZE | `#D96A2B` | `#9A3F12` | `#F7DDCF` | `img_tea_ready` (cay_standart) |
| PERFECT | TAM DEMİNDE | `#C0262F` | `#9E1B24` | `#F5D5D3` | `img_tea_ready` |
| OVER_STEEPED | BAYATLIYOR | `#8A2A3B` | `#7A2233` | `#EBD5D8` | `img_tea_ready` |
| SPOILED | İÇİLMEZ | `#4A3029` | `#3D2A24` | `#E3DCD8` | `img_tea_spoiled` (cay_zift) |

Titles and descriptions: `handover/02-functional-spec.md §2` (identical in the design).

## 3. Neutral palette

| Token | Hex | Use |
|---|---|---|
| `bg` | `#F5F3EF` | screen background |
| `text_primary` | `#1F1A17` | title, elapsed, clock |
| `text_secondary` | `#4A423B` | description, date, next line |
| `muted` | `#6F675F` | suffixes, offsets, `:SS` |
| `disabled` | `#A69C91` | idle elapsed |
| `line` | `#E4DFD8` | header border, bar tracks |
| `outline` | `#CFC7BD` | secondary button border |
| `text_button_secondary` | `#2A231E` | Sıfırla text |
| `ok` (Wi-Fi connected icon) | `#2F7D4F` | Wi-Fi icon when connected |

Spec tokens mapping **[D4]**: `ok` status → state `deep` (FRESH/PERFECT), `warn` → OVER `deep`, `danger` → SPOILED `deep`. For the Wi-Fi warning icon and the overlay error line use `#B4541A` (warn) and `#A32020` (danger) — check contrast ≥ 4.5:1 on `bg`.

## 4. Type scale [D5]

| Role | Font | Size | Weight | Glyphs |
|---|---|---|---|---|
| Caps labels (chip) | Inter | 13 (render 12–13) | Bold | full TR range |
| Small text, offsets, suffix, next line | Inter | 14 | Regular | full TR range |
| Date, body, buttons, description | Inter | 17 | Regular / SemiBold | full TR range + symbols |
| Title | Inter | 34 | Bold | full TR range |
| Header clock | Space Grotesk | 26 | SemiBold | `0-9 : -` |
| Elapsed | Space Grotesk | 56 | SemiBold | `0-9 : -` |

Glyph ranges and FontAwesome symbol merge: `handover/04-ui-spec.md §4`. Prefer one weight per size to save flash (e.g. 17 SemiBold for buttons only if flash allows; otherwise Regular everywhere at 17).

## 5. Not in the design (from the specs, still required)
- Settings overlay (04 §5), "Çay hazır!" toast (04 §5a), Wi-Fi banner during provisioning (FR-19), Wi-Fi tap toast (04 §2), forget-Wi-Fi confirmation dialog (FR-23). Style them with the tokens above: overlay card 520×360, radius 14, bg `#FFFFFF`, backdrop `#000` at 50 % opacity.
