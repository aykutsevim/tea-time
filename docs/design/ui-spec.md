# 04 — UI Specification (main page)

Display: **800 × 480**, landscape, RGB565, capacitive touch. One screen with no tabs. Settings and dialogs are modal overlays on top of it.

## 1. Layout (wireframe)

Implement this design in this codebase:
https://claude.ai/code/artifact/e47e3c8d-fd0e-46bd-8792-d9b02ff9a0ba

Read the design's files from that link. Match how it looks, using this codebase's own components and conventions.

## 2. UI states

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
