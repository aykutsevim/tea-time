# Font sources

All fonts are licensed under the SIL Open Font License 1.1 (redistribution allowed; license files alongside).
`tools/gen_fonts.mjs` verifies these SHA-256 values and refuses to run on a mismatch.

| File | Family / weight | Source (pinned) | SHA-256 |
|---|---|---|---|
| `Inter-Regular.ttf` | Inter 400 | `https://github.com/rsms/inter/releases/download/v4.1/Inter-4.1.zip` → `extras/ttf/Inter-Regular.ttf` (tag **v4.1**) | `40d692fce188e4471e2b3cba937be967878f631ad3ebbbdcd587687c7ebe0c82` |
| `Inter-Bold.ttf` | Inter 700 | same zip → `extras/ttf/Inter-Bold.ttf` | `288316099b1e0a47a4716d159098005eef7c0066921f34e3200393dbdb01947f` |
| `SpaceGrotesk-Bold.ttf` | Space Grotesk 700 | `https://raw.githubusercontent.com/floriankarsten/space-grotesk/2.0.0/fonts/ttf/static/SpaceGrotesk-Bold.ttf` (tag **2.0.0**) | `7209bbb75fc0f5c546a5f5773b0db74ffc6abf04c2148c1105cace5765a96bdb` |

Licenses: `OFL-Inter.txt` (from the Inter zip `LICENSE.txt`), `OFL-SpaceGrotesk.txt` (repo `OFL.txt` at tag 2.0.0).

Not stored here: FontAwesome 5 (`FontAwesome5-Solid+Brands+Regular.woff`) is taken from `managed_components/lvgl__lvgl/scripts/built_in_font/` — the same file LVGL uses for its `LV_SYMBOL_*` glyphs.

## Deviation from the design

The design (ui-spec §3.3, D5) uses Space Grotesk **SemiBold (600)** for the clock and the elapsed digits. Tag 2.0.0 ships static Light/Regular/Medium/Bold TTFs and a variable font only; `lv_font_conv` cannot instance a variable font at weight 600. **Bold (700)** is used instead (slightly heavier digits; better legibility from a distance, SC-008).
