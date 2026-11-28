# Generated images

**Do not edit the `.c` files.** Original PNGs in `assets/images/` are preserved untouched. Regenerate with (repo root):

```sh
npm ci --prefix tools
node tools/gen_images.mjs
```

Format: `LV_IMG_CF_TRUE_COLOR_ALPHA`, 16-bit RGB565 (`LV_COLOR_16_SWAP=0`) + 8-bit alpha, 3 bytes per pixel. One array per image (legacy bug B3). No logo (decisions D2).

| Symbol | Source | Size | Alpha / processing | Used for |
|---|---|---|---|---|
| `img_tea_idle` | `assets/images/cay_demle.png` | 156×156 | dark-bg chroma key + white-matte decontamination, box-downscaled from 200×200 | IDLE (teapot) |
| `img_tea_brewing` | `assets/images/cay_acik.png` | 156×156 | dark-bg chroma key + white-matte decontamination, box-downscaled from 200×200 | BREWING (light tea) |
| `img_tea_ready` | `assets/images/cay_standart.png` | 156×156 | dark-bg chroma key + white-matte decontamination, box-downscaled from 200×200 | FRESH / PERFECT / OVER_STEEPED (red tea) |
| `img_tea_spoiled` | `assets/images/cay_zift.png` | 156×156 | dark-bg chroma key + white-matte decontamination, box-downscaled from 200×200 | SPOILED (dark tea) |

Dark-background keying: chroma-aware border flood fill removes white background, JPEG blocks, and neutral drop shadows; white-matte colour decontamination recovers smooth alpha and interior foreground RGB along the silhouette; clear glass rims are converted to subtle translucent glass glints for dark halos.
