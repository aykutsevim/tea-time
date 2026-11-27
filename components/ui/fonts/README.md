# Generated fonts

**Do not edit the `.c` files.** Regenerate with (repo root):

```sh
npm ci --prefix tools
node tools/gen_fonts.mjs
```

Sources and SHA-256: `tools/fonts/SOURCES.md` (Inter v4.1, Space Grotesk 2.0.0, all OFL 1.1). FontAwesome 5 comes from LVGL's
`managed_components/lvgl__lvgl/scripts/built_in_font/` (run `idf.py build` once first).

| Symbol | Font | Size | Glyphs | Used for (docs/design/ui-spec.md §3.3) |
|---|---|---|---|---|
| `font_inter_14` | Inter Regular | 14 | Turkish range | small text, suffix, next line, footer |
| `font_inter_17` | Inter Regular + FontAwesome play | 17 | Turkish range + `LV_SYMBOL_PLAY` | date, description, buttons |
| `font_inter_13b` | Inter Bold | 13 | Turkish range | chip, current footer stage |
| `font_inter_34b` | Inter Bold | 34 | Turkish range | title |
| `font_grotesk_26` | Space Grotesk Bold | 26 | space, `-`, `0-9`, `:` | header clock |
| `font_grotesk_56` | Space Grotesk Bold | 56 | space, `-`, `0-9`, `:` | elapsed |
| `font_icons_20` | FontAwesome 5 | 20 | settings, wifi, warning, volume, mute | header icons |

Turkish range: `0x20-0x7E,0xB0,0xC2,0xC7,0xD6,0xDC,0xE2,0xE7,0xF6,0xFC,0x11E,0x11F,0x130,0x131,0x15E,0x15F,0x2014,0x2192` (ASCII, °, Â Ç Ö Ü â ç ö ü, Ğ ğ İ ı Ş ş, — →).

## Exact commands

```sh
npx lv_font_conv --format lvgl --bpp 4 --no-compress --lv-include lvgl.h --size 14 --font tools/fonts/Inter-Regular.ttf --range 0x20-0x7E,0xB0,0xC2,0xC7,0xD6,0xDC,0xE2,0xE7,0xF6,0xFC,0x11E,0x11F,0x130,0x131,0x15E,0x15F,0x2014,0x2192 -o components/ui/fonts/font_inter_14.c
npx lv_font_conv --format lvgl --bpp 4 --no-compress --lv-include lvgl.h --size 17 --font tools/fonts/Inter-Regular.ttf --range 0x20-0x7E,0xB0,0xC2,0xC7,0xD6,0xDC,0xE2,0xE7,0xF6,0xFC,0x11E,0x11F,0x130,0x131,0x15E,0x15F,0x2014,0x2192 --font managed_components/lvgl__lvgl/scripts/built_in_font/FontAwesome5-Solid+Brands+Regular.woff --range 0xF04B -o components/ui/fonts/font_inter_17.c
npx lv_font_conv --format lvgl --bpp 4 --no-compress --lv-include lvgl.h --size 13 --font tools/fonts/Inter-Bold.ttf --range 0x20-0x7E,0xB0,0xC2,0xC7,0xD6,0xDC,0xE2,0xE7,0xF6,0xFC,0x11E,0x11F,0x130,0x131,0x15E,0x15F,0x2014,0x2192 -o components/ui/fonts/font_inter_13b.c
npx lv_font_conv --format lvgl --bpp 4 --no-compress --lv-include lvgl.h --size 34 --font tools/fonts/Inter-Bold.ttf --range 0x20-0x7E,0xB0,0xC2,0xC7,0xD6,0xDC,0xE2,0xE7,0xF6,0xFC,0x11E,0x11F,0x130,0x131,0x15E,0x15F,0x2014,0x2192 -o components/ui/fonts/font_inter_34b.c
npx lv_font_conv --format lvgl --bpp 4 --no-compress --lv-include lvgl.h --size 26 --font tools/fonts/SpaceGrotesk-Bold.ttf --range 0x20,0x2D,0x30-0x3A -o components/ui/fonts/font_grotesk_26.c
npx lv_font_conv --format lvgl --bpp 4 --no-compress --lv-include lvgl.h --size 56 --font tools/fonts/SpaceGrotesk-Bold.ttf --range 0x20,0x2D,0x30-0x3A -o components/ui/fonts/font_grotesk_56.c
npx lv_font_conv --format lvgl --bpp 4 --no-compress --lv-include lvgl.h --size 20 --font managed_components/lvgl__lvgl/scripts/built_in_font/FontAwesome5-Solid+Brands+Regular.woff --range 0xF013,0xF1EB,0xF071,0xF028,0xF026 -o components/ui/fonts/font_icons_20.c
```
