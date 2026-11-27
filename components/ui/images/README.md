# Generated images

**Do not edit the `.c` files.** Regenerate with (repo root):

```sh
npm ci --prefix tools
node tools/gen_images.mjs
```

Format: `LV_IMG_CF_TRUE_COLOR_ALPHA`, 16-bit RGB565 (`LV_COLOR_16_SWAP=0`) + 8-bit alpha, 3 bytes per pixel. One array per image (legacy bug B3).

| Symbol | Source | Size | Alpha | Used for |
|---|---|---|---|---|
| `img_tea_idle` | `assets/images/cay_demle.png` | 200×200 | background keyed (flood fill + soft edge) | IDLE (teapot) |
| `img_tea_brewing` | `assets/images/cay_acik.png` | 200×200 | background keyed (flood fill + soft edge) | BREWING (light tea) |
| `img_tea_ready` | `assets/images/cay_standart.png` | 200×200 | background keyed (flood fill + soft edge) | FRESH / PERFECT / OVER_STEEPED (red tea) |
| `img_tea_spoiled` | `assets/images/cay_zift.png` | 200×200 | background keyed (flood fill + soft edge) | SPOILED (dark tea) |
| `img_logo` | `assets/images/rdc_partner_s.png` | 225×40 | own alpha | header logo |

Background keying (tea images): flood fill from the border over pixels with `min(r,g,b) >= 235`; filled pixels and their
direct neighbours get `alpha = clamp((255 - min(r,g,b)) * 255 / 20)` and are un-premultiplied against white.
White highlights inside the object are not connected to the border and stay opaque.
