# Assets

Source of truth for all images. Used by slice 03 (image generation into `components/ui/images/`). Legacy LVGL 8 conversions are kept for reference only in `docs/legacy/lvgl8_c_arrays/`.

## Inventory

| File | Size | PNG type | Used for |
|---|---|---|---|
| `images/cay_demle.png` | 200×200 | RGB (no alpha, white bg) | IDLE: copper Turkish double teapot (*çaydanlık*) |
| `images/cay_acik.png` | 200×200 | RGB (no alpha, white bg) | BREWING: tea glass, light (*açık*) tea |
| `images/cay_standart.png` | 200×200 | RGB (no alpha, white bg) | FRESH / PERFECT / OVER_STEEPED: tea glass, standard red tea |
| `images/cay_zift.png` | 200×200 | RGB (no alpha, white bg) | SPOILED: tea glass, very dark (*zift* = tar) |
| `images/rdc_partner_s.png` | 225×40 | RGBA | Header logo |
| `images/rdc_partner.png` | 1420×252 | RGBA | High-resolution logo master (not used on device) |

`lvgl8_c_arrays/` holds the legacy LVGL **v8** conversions:
- `cay_demle.c`, `cay_standart.c`, `cay_zift.c`, `rdc_partner_s.c`: `LV_IMG_CF_TRUE_COLOR_ALPHA`, with blocks for all colour depths.
- `cay_acik.c`: `LV_IMG_CF_INDEXED_4BIT` (16 colours, 20 KB). It looks visibly posterised compared with the others. **Regenerate it as true colour** for consistency.

## Recommendation for the new repo

Treat the PNGs as the source of truth and regenerate the C arrays as part of the repo:

- LVGL v8: use the offline converter `lvgl/lv_img_conv` (`npx` / node) or the online converter at lvgl.io/tools/imageconverter (v8 tab).
  - Tea images: the backgrounds are solid white, and the card they sit in is white (ui-spec §3 `card`). **`CF_TRUE_COLOR` (RGB565, no alpha) is enough** and saves 1/3 of the space (80 KB vs 120 KB each). Use `CF_TRUE_COLOR_ALPHA` only if the card colour changes.
  - Logo: `CF_TRUE_COLOR_ALPHA` (it has real transparency).
  - Colour depth 16, no swap (`LV_COLOR_16_SWAP=0`).
- Name the symbols `img_tea_idle`, `img_tea_brewing`, `img_tea_ready`, `img_tea_spoiled`, `img_logo`, and keep the mapping to file names in `components/ui/images/README.md`.
- Never compile two files that define the same symbol (legacy bug B3).

## Image ↔ state map

| State | Image |
|---|---|
| IDLE | cay_demle |
| BREWING | cay_acik |
| FRESH | cay_standart |
| PERFECT | cay_standart |
| OVER_STEEPED | cay_standart |
| SPOILED | cay_zift |

## Licensing
The tea images and the RDC Partner logo came with the legacy project. Their source and licence are not recorded. Confirm the rights before any public release (see decisions Q6).
