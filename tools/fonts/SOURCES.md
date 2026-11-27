# Font sources (Design B · Gece Ocağı)

All fonts are licensed under the SIL Open Font License 1.1 (redistribution allowed; license files alongside).
`tools/gen_fonts.mjs` verifies these SHA-256 values and refuses to run on a mismatch.

| File | Family / weight | Source (pinned commit) | SHA-256 |
|---|---|---|---|
| `DMSans-Regular.ttf` | DM Sans 400 | `https://raw.githubusercontent.com/googlefonts/dm-fonts/4412393b7d2de9fe7a92064c2dce9b5af5d7fd26/Sans/fonts/ttf/DMSans-Regular.ttf` | `a95a338942aa357145427be7c963ff691f9fe859c3512d9c0483e1914d57a208` |
| `DMSans-SemiBold.ttf` | DM Sans 600 | same commit, `Sans/fonts/ttf/DMSans-SemiBold.ttf` | `52897fabe96fa9dfe59b52681b57493f6bdce268ca3add5b82d701460ecc100d` |
| `DMSans-Bold.ttf` | DM Sans 700 | same commit, `Sans/fonts/ttf/DMSans-Bold.ttf` | `6a6924b35d757e32b21d611733d5b9a7bb6234b07b75334b0e2d2359985b26ee` |
| `DMMono-Medium.ttf` | DM Mono 500 | `https://raw.githubusercontent.com/google/fonts/986a8089ce76db1064d1baf745dcde8cde756f45/ofl/dmmono/DMMono-Medium.ttf` | `fd327daf461db87b44a87def475d251bf03b997f7c07d9680592d75dbbfaad0b` |

Licenses: `OFL-DMSans.txt` (dm-fonts `Sans/OFL.txt` at the commit above), `OFL-DMMono.txt` (google/fonts `ofl/dmmono/OFL.txt` at the commit above).

Why these repositories: Google Fonts publishes DM Sans only as a variable font (`DMSans[opsz,wght].ttf`), which `lv_font_conv` cannot instance at a fixed weight; the upstream `googlefonts/dm-fonts` repository has the static weights. DM Mono is static in `google/fonts`.

Not stored here: FontAwesome 5 (`FontAwesome5-Solid+Brands+Regular.woff`) is taken from `managed_components/lvgl__lvgl/scripts/built_in_font/` — the same file LVGL uses for its `LV_SYMBOL_*` glyphs.

History: Design A used Inter v4.1 and Space Grotesk 2.0.0; replaced on 2026-11-27 when the owner chose Design B (decisions D0, D5).
