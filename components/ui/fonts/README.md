# Generated fonts

**Do not edit the `.c` files.** Regenerate with (repo root):

```sh
npm ci --prefix tools
node tools/gen_fonts.mjs
```

Sources and SHA-256: `tools/fonts/SOURCES.md` (DM Sans and DM Mono at pinned commits, all OFL 1.1). FontAwesome 5 comes from LVGL's
`managed_components/lvgl__lvgl/scripts/built_in_font/` (run `idf.py build` once first).

| Symbol | Font | Size | Glyphs | Used for (docs/design/ui-spec.md §3.3) |
|---|---|---|---|---|
| `font_dmsans_12b` | DM Sans Bold | 12 | Turkish range | chip |
| `font_dmsans_14` | DM Sans Regular | 14 | Turkish range | weekday, suffix, next line, list names |
| `font_dmsans_14b` | DM Sans Bold | 14 | Turkish range | current list name |
| `font_dmsans_15` | DM Sans Regular | 15 | Turkish range | description |
| `font_dmsans_17sb` | DM Sans SemiBold + FontAwesome play | 17 | Turkish range + `LV_SYMBOL_PLAY` | date, buttons |
| `font_dmsans_31b` | DM Sans Bold | 31 | Turkish range | title |
| `font_dmmono_14` | DM Mono Medium | 14 | Turkish range without → (not in DM Mono) | list offsets and times |
| `font_dmmono_16` | DM Mono Medium | 16 | space, `-`, `0-9`, `:` | header clock seconds |
| `font_dmmono_40` | DM Mono Medium | 40 | space, `-`, `0-9`, `:` | header clock |
| `font_dmmono_46` | DM Mono Medium | 46 | space, `-`, `0-9`, `:` | elapsed |
| `font_icons_20` | FontAwesome 5 | 20 | settings, wifi, warning, volume, mute | header icons, SPOILED warning |

Turkish range: `0x20-0x7E,0xB0,0xC2,0xC7,0xD6,0xDC,0xE2,0xE7,0xF6,0xFC,0x11E,0x11F,0x130,0x131,0x15E,0x15F,0x2014,0x2192` (ASCII, °, Â Ç Ö Ü â ç ö ü, Ğ ğ İ ı Ş ş, — →).

## Exact commands

```sh
npx lv_font_conv --format lvgl --bpp 4 --no-compress --lv-include lvgl.h --size 12 --font tools/fonts/DMSans-Bold.ttf --range 0x20-0x7E,0xB0,0xC2,0xC7,0xD6,0xDC,0xE2,0xE7,0xF6,0xFC,0x11E,0x11F,0x130,0x131,0x15E,0x15F,0x2014,0x2192 -o components/ui/fonts/font_dmsans_12b.c
npx lv_font_conv --format lvgl --bpp 4 --no-compress --lv-include lvgl.h --size 14 --font tools/fonts/DMSans-Regular.ttf --range 0x20-0x7E,0xB0,0xC2,0xC7,0xD6,0xDC,0xE2,0xE7,0xF6,0xFC,0x11E,0x11F,0x130,0x131,0x15E,0x15F,0x2014,0x2192 -o components/ui/fonts/font_dmsans_14.c
npx lv_font_conv --format lvgl --bpp 4 --no-compress --lv-include lvgl.h --size 14 --font tools/fonts/DMSans-Bold.ttf --range 0x20-0x7E,0xB0,0xC2,0xC7,0xD6,0xDC,0xE2,0xE7,0xF6,0xFC,0x11E,0x11F,0x130,0x131,0x15E,0x15F,0x2014,0x2192 -o components/ui/fonts/font_dmsans_14b.c
npx lv_font_conv --format lvgl --bpp 4 --no-compress --lv-include lvgl.h --size 15 --font tools/fonts/DMSans-Regular.ttf --range 0x20-0x7E,0xB0,0xC2,0xC7,0xD6,0xDC,0xE2,0xE7,0xF6,0xFC,0x11E,0x11F,0x130,0x131,0x15E,0x15F,0x2014,0x2192 -o components/ui/fonts/font_dmsans_15.c
npx lv_font_conv --format lvgl --bpp 4 --no-compress --lv-include lvgl.h --size 17 --font tools/fonts/DMSans-SemiBold.ttf --range 0x20-0x7E,0xB0,0xC2,0xC7,0xD6,0xDC,0xE2,0xE7,0xF6,0xFC,0x11E,0x11F,0x130,0x131,0x15E,0x15F,0x2014,0x2192 --font managed_components/lvgl__lvgl/scripts/built_in_font/FontAwesome5-Solid+Brands+Regular.woff --range 0xF04B -o components/ui/fonts/font_dmsans_17sb.c
npx lv_font_conv --format lvgl --bpp 4 --no-compress --lv-include lvgl.h --size 31 --font tools/fonts/DMSans-Bold.ttf --range 0x20-0x7E,0xB0,0xC2,0xC7,0xD6,0xDC,0xE2,0xE7,0xF6,0xFC,0x11E,0x11F,0x130,0x131,0x15E,0x15F,0x2014,0x2192 -o components/ui/fonts/font_dmsans_31b.c
npx lv_font_conv --format lvgl --bpp 4 --no-compress --lv-include lvgl.h --size 14 --font tools/fonts/DMMono-Medium.ttf --range 0x20-0x7E,0xB0,0xC2,0xC7,0xD6,0xDC,0xE2,0xE7,0xF6,0xFC,0x11E,0x11F,0x130,0x131,0x15E,0x15F,0x2014 -o components/ui/fonts/font_dmmono_14.c
npx lv_font_conv --format lvgl --bpp 4 --no-compress --lv-include lvgl.h --size 16 --font tools/fonts/DMMono-Medium.ttf --range 0x20,0x2D,0x30-0x3A -o components/ui/fonts/font_dmmono_16.c
npx lv_font_conv --format lvgl --bpp 4 --no-compress --lv-include lvgl.h --size 40 --font tools/fonts/DMMono-Medium.ttf --range 0x20,0x2D,0x30-0x3A -o components/ui/fonts/font_dmmono_40.c
npx lv_font_conv --format lvgl --bpp 4 --no-compress --lv-include lvgl.h --size 46 --font tools/fonts/DMMono-Medium.ttf --range 0x20,0x2D,0x30-0x3A -o components/ui/fonts/font_dmmono_46.c
npx lv_font_conv --format lvgl --bpp 4 --no-compress --lv-include lvgl.h --size 20 --font managed_components/lvgl__lvgl/scripts/built_in_font/FontAwesome5-Solid+Brands+Regular.woff --range 0xF013,0xF1EB,0xF071,0xF028,0xF026 -o components/ui/fonts/font_icons_20.c
```
