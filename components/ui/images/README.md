# Generated images

**Do not edit the `.c` files.** Regenerate with (repo root):

```sh
npm ci --prefix tools
node tools/gen_images.mjs
```

Format: `LV_IMG_CF_TRUE_COLOR_ALPHA`, 16-bit RGB565 (`LV_COLOR_16_SWAP=0`) + 8-bit alpha, 3 bytes per pixel. One array per image (legacy bug B3). No logo (decisions D2).

| Symbol | Source | Size | Alpha / processing | Used for |
|---|---|---|---|---|
| `img_tea_idle` | `assets/images/cay_demle.png` | 156×156 | background keyed (flood fill + soft edge), box-downscaled from 200×200 | IDLE (teapot) |
| `img_tea_brewing` | `assets/images/cay_acik.png` | 156×156 | background keyed (flood fill + soft edge), box-downscaled from 200×200 | BREWING (light tea) |
| `img_tea_ready` | `assets/images/cay_standart.png` | 156×156 | background keyed (flood fill + soft edge), box-downscaled from 200×200 | FRESH / PERFECT / OVER_STEEPED (red tea) |
| `img_tea_spoiled` | `assets/images/cay_zift.png` | 156×156 | background keyed (flood fill + soft edge), box-downscaled from 200×200 | SPOILED (dark tea) |

Background keying (tea images): flood fill from the border over pixels with `min(r,g,b) >= 235`; filled pixels and their
direct neighbours get `alpha = clamp((255 - min(r,g,b)) * 255 / 20)` and are un-premultiplied against white.
White highlights inside the object are not connected to the border and stay opaque.
