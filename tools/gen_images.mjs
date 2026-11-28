#!/usr/bin/env node
// Converts the tea images in assets/images/ into LVGL 8 C image arrays (156x156, Design B) for components/ui (specs/004-main-screen/research.md R4).
// Originals in assets/images/ are never modified.
// Usage (repo root): npm ci --prefix tools && node tools/gen_images.mjs [--preview <dir>]
//
// Background keying for dark themes (Design B · Gece Ocağı):
// 1. Chroma-aware flood fill from the image border removes pure white, JPEG compression blocks, and
//    neutral grey drop shadows on white without entering warm copper or coloured tea interiors.
// 2. White-matte colour decontamination recovers smooth alpha and interior foreground RGB on the
//    anti-aliased silhouette band so no white fringe remains on dark backgrounds.
// 3. Area-average (box) downscale on premultiplied colour to 156x156.
// Format: LV_IMG_CF_TRUE_COLOR_ALPHA, 16-bit colour, LV_COLOR_16_SWAP = 0 -> [rgb565 lo, rgb565 hi, alpha].

import { mkdirSync, readFileSync, writeFileSync } from 'node:fs';
import { dirname, join } from 'node:path';
import { fileURLToPath } from 'node:url';
import pngjs from 'pngjs';

const { PNG } = pngjs;
const ROOT = join(dirname(fileURLToPath(import.meta.url)), '..');
const SRC_DIR = join(ROOT, 'assets', 'images');
const OUT_DIR = join(ROOT, 'components', 'ui', 'images');

// Design B · Gece Ocağı (decisions D9): images 156x156 on a dark halo circle; no logo (D2).
const TARGET = 156;
// kind: 'teapot' (opaque copper + dark handles, neutral drop shadow under base)
//       'glass'  (clear glass upper rim + coloured tea body + glass base, JPEG fringe on white)
const IMAGES = [
  { symbol: 'img_tea_idle', file: 'cay_demle.png', kind: 'teapot', use: 'IDLE (teapot)', preview: [0x21, 0x1b, 0x17] },
  { symbol: 'img_tea_brewing', file: 'cay_acik.png', kind: 'glass', use: 'BREWING (light tea)', preview: [0x2a, 0x20, 0x17] },
  { symbol: 'img_tea_ready', file: 'cay_standart.png', kind: 'glass', use: 'FRESH / PERFECT / OVER_STEEPED (red tea)', preview: [0x2b, 0x1c, 0x15] },
  { symbol: 'img_tea_spoiled', file: 'cay_zift.png', kind: 'glass', use: 'SPOILED (dark tea)', preview: [0x3a, 0x1d, 0x1f] },
];

const clamp = (v, lo, hi) => (v < lo ? lo : v > hi ? hi : v);

// Area-average (box) resample on premultiplied colour, separable, deterministic.
function resample(png, size) {
  const { width: sw, height: sh, data } = png;
  const pre = new Float64Array(sw * sh * 4);
  for (let p = 0; p < sw * sh; p++) {
    const a = data[p * 4 + 3] / 255;
    pre[p * 4] = data[p * 4] * a;
    pre[p * 4 + 1] = data[p * 4 + 1] * a;
    pre[p * 4 + 2] = data[p * 4 + 2] * a;
    pre[p * 4 + 3] = data[p * 4 + 3];
  }
  const axis = (srcLen, dstLen) => {
    const s = srcLen / dstLen;
    const taps = [];
    for (let d = 0; d < dstLen; d++) {
      const x0 = d * s, x1 = (d + 1) * s, w = [];
      for (let i = Math.floor(x0); i < Math.ceil(x1); i++) {
        const cover = Math.min(x1, i + 1) - Math.max(x0, i);
        if (cover > 0) w.push([i, cover / s]);
      }
      taps.push(w);
    }
    return taps;
  };
  const tx = axis(sw, size), ty = axis(sh, size);
  const tmp = new Float64Array(size * sh * 4);
  for (let y = 0; y < sh; y++) {
    for (let x = 0; x < size; x++) {
      for (const [i, w] of tx[x]) {
        for (let c = 0; c < 4; c++) tmp[(y * size + x) * 4 + c] += pre[(y * sw + i) * 4 + c] * w;
      }
    }
  }
  const out = new PNG({ width: size, height: size });
  for (let y = 0; y < size; y++) {
    for (let x = 0; x < size; x++) {
      const acc = [0, 0, 0, 0];
      for (const [j, w] of ty[y]) {
        for (let c = 0; c < 4; c++) acc[c] += tmp[(j * size + x) * 4 + c] * w;
      }
      const a = acc[3];
      const p = (y * size + x) * 4;
      out.data[p + 3] = clamp(Math.round(a), 0, 255);
      for (let c = 0; c < 3; c++) out.data[p + c] = a > 0 ? clamp(Math.round(acc[c] / (a / 255)), 0, 255) : 0;
    }
  }
  return out;
}

// Optional: --preview <dir> writes <symbol>.png composited on its circle colour, for visual checks.
const previewArg = process.argv.indexOf('--preview');
const PREVIEW_DIR = previewArg > 0 ? process.argv[previewArg + 1] : null;

function writePreview(png, bg, path) {
  const out = new PNG({ width: png.width, height: png.height });
  for (let p = 0; p < png.width * png.height; p++) {
    const a = png.data[p * 4 + 3] / 255;
    for (let c = 0; c < 3; c++) out.data[p * 4 + c] = Math.round(png.data[p * 4 + c] * a + bg[c] * (1 - a));
    out.data[p * 4 + 3] = 255;
  }
  writeFileSync(path, PNG.sync.write(out));
}

// Compute shortest 8-connected distance (up to maxDist) from mask==1 pixels.
function distanceFromMask(mask, w, h, maxDist) {
  const dist = new Uint8Array(w * h);
  dist.fill(255);
  const queue = [];
  for (let p = 0; p < w * h; p++) {
    if (mask[p]) {
      dist[p] = 0;
      queue.push(p);
    }
  }
  let head = 0;
  while (head < queue.length) {
    const p = queue[head++];
    const d = dist[p];
    if (d >= maxDist) continue;
    const x = p % w;
    const y = (p - x) / w;
    for (let dy = -1; dy <= 1; dy++) {
      const ny = y + dy;
      if (ny < 0 || ny >= h) continue;
      for (let dx = -1; dx <= 1; dx++) {
        if (dx === 0 && dy === 0) continue;
        const nx = x + dx;
        if (nx < 0 || nx >= w) continue;
        const np = ny * w + nx;
        if (dist[np] > d + 1) {
          dist[np] = d + 1;
          queue.push(np);
        }
      }
    }
  }
  return dist;
}

// Find average colour of nearby core foreground pixels (dist >= minCoreDist) for colour decontamination.
function sampleCoreColor(data, dist, w, h, x, y, minCoreDist, radius) {
  let sr = 0, sg = 0, sb = 0, sw = 0;
  for (let dy = -radius; dy <= radius; dy++) {
    const ny = y + dy;
    if (ny < 0 || ny >= h) continue;
    for (let dx = -radius; dx <= radius; dx++) {
      const nx = x + dx;
      if (nx < 0 || nx >= w) continue;
      const np = ny * w + nx;
      if (dist[np] >= minCoreDist) {
        const wgt = 1 / (dx * dx + dy * dy + 0.5);
        sr += data[np * 4] * wgt;
        sg += data[np * 4 + 1] * wgt;
        sb += data[np * 4 + 2] * wgt;
        sw += wgt;
      }
    }
  }
  if (sw === 0) return null;
  return [sr / sw, sg / sw, sb / sw];
}

// Key a white-studio product image so it composites cleanly onto a dark/black background.
function keyForDarkBg(png, kind) {
  const { width: w, height: h, data } = png;
  const orig = new Uint8ClampedArray(data);
  const bg = new Uint8Array(w * h);

  // Step 1: Border flood fill over background (pure white + JPEG noise + teapot neutral drop shadow).
  const isBgPixel = (p) => {
    const r = orig[p * 4], g = orig[p * 4 + 1], b = orig[p * 4 + 2];
    const hi = Math.max(r, g, b);
    const lo = Math.min(r, g, b);
    const sat = hi - lo;
    if (kind === 'teapot') {
      // Copper is warm (sat > 18); dark wood handles are dark (lo < 85).
      // Neutral white/grey studio background and bottom drop shadow have low saturation.
      return (lo >= 224) || (lo >= 85 && sat <= 18);
    }
    // Tea glass: clear white background + JPEG ringing blocks without crossing the faint glass rim or base.
    return (lo >= 238) || (lo >= 230 && sat <= 10);
  };

  const stack = [];
  for (let x = 0; x < w; x++) { stack.push(x, (h - 1) * w + x); }
  for (let y = 0; y < h; y++) { stack.push(y * w, y * w + w - 1); }
  while (stack.length) {
    const p = stack.pop();
    if (bg[p] || !isBgPixel(p)) continue;
    bg[p] = 1;
    const x = p % w;
    const y = (p - x) / w;
    if (x > 0) stack.push(p - 1);
    if (x < w - 1) stack.push(p + 1);
    if (y > 0) stack.push(p - w);
    if (y < h - 1) stack.push(p + w);
  }

  // For the tea glass, also remove enclosed pure-white background seen through the empty upper
  // glass rim (above the liquid meniscus, y < 56) while keeping the glass rim & side walls.
  if (kind === 'glass') {
    for (let y = 16; y < 56; y++) {
      for (let x = 40; x < w - 40; x++) {
        const p = y * w + x;
        if (bg[p]) continue;
        const r = orig[p * 4], g = orig[p * 4 + 1], b = orig[p * 4 + 2];
        const lo = Math.min(r, g, b);
        const hi = Math.max(r, g, b);
        if (lo >= 236 && (hi - lo) <= 12) {
          bg[p] = 1;
        }
      }
    }
  }

  // Remove isolated 1-2 px JPEG speckles floating in the background.
  for (let p = 0; p < w * h; p++) {
    if (bg[p]) continue;
    const x = p % w, y = (p - x) / w;
    let fgNbrs = 0;
    for (let dy = -1; dy <= 1; dy++) {
      const ny = y + dy;
      if (ny < 0 || ny >= h) continue;
      for (let dx = -1; dx <= 1; dx++) {
        if (dx === 0 && dy === 0) continue;
        const nx = x + dx;
        if (nx < 0 || nx >= w) continue;
        if (!bg[ny * w + nx]) fgNbrs++;
      }
    }
    if (fgNbrs <= 1) bg[p] = 1;
  }

  const dist = distanceFromMask(bg, w, h, 4);

  // Step 2: Assign alpha and decontaminate white-matted edge pixels.
  for (let p = 0; p < w * h; p++) {
    if (bg[p]) {
      data[p * 4] = 0;
      data[p * 4 + 1] = 0;
      data[p * 4 + 2] = 0;
      data[p * 4 + 3] = 0;
      continue;
    }

    const x = p % w, y = (p - x) / w;
    const r = orig[p * 4], g = orig[p * 4 + 1], b = orig[p * 4 + 2];
    const d = dist[p];

    // Special handling for the clear glass rim (top 50 px of tea glass): on white it is drawn as
    // dark grey ink over white; invert darkness into warm-white translucent glass glint on dark bg!
    if (kind === 'glass' && y < 50) {
      const lum = 0.299 * r + 0.587 * g + 0.114 * b;
      const sat = Math.max(r, g, b) - Math.min(r, g, b);
      if (sat <= 24) {
        // Darkness on white becomes subtle luminous glass rim alpha on dark background.
        const rimA = clamp(Math.round(((244 - lum) / 140) * 215), 0, 215);
        data[p * 4] = 228;
        data[p * 4 + 1] = 218;
        data[p * 4 + 2] = 208;
        data[p * 4 + 3] = rimA;
        continue;
      }
    }

    // For the teapot bottom edge (where residual grey shadow touches the copper base), drop
    // low-saturation outer rim pixels cleanly.
    const hi = Math.max(r, g, b);
    const lo = Math.min(r, g, b);
    const sat = hi - lo;
    const lum = 0.299 * r + 0.587 * g + 0.114 * b;

    if (kind === 'teapot' && d <= 2 && sat <= 24 && lum >= 120) {
      data[p * 4] = 0;
      data[p * 4 + 1] = 0;
      data[p * 4 + 2] = 0;
      data[p * 4 + 3] = 0;
      continue;
    }

    if (d <= 2) {
      // Exact white-matte alpha recovery against nearest interior foreground colour:
      // C_obs = a * C_fg + (1 - a) * 255  =>  a = dist(C_obs, 255) / dist(C_fg, 255)
      const fg = sampleCoreColor(orig, dist, w, h, x, y, 3, 4) || sampleCoreColor(orig, dist, w, h, x, y, 2, 4);
      if (fg) {
        const fgLum = 0.299 * fg[0] + 0.587 * fg[1] + 0.114 * fg[2];
        // Only treat pixel as white-contaminated when observed pixel is lighter than interior fg
        // or sits on the immediate 1-px silhouette edge.
        if (lum > fgLum + 6 || d === 1) {
          const dObs = Math.hypot(255 - r, 255 - g, 255 - b);
          const dFg = Math.hypot(255 - fg[0], 255 - fg[1], 255 - fg[2]);
          let af = dFg > 12 ? clamp(dObs / dFg, 0, 1) : 1;
          // Gently soften the outermost 1-px rim so edges melt smoothly into dark halos.
          if (d === 1) af = clamp(af * 0.85, 0, 1);
          data[p * 4] = clamp(Math.round(fg[0]), 0, 255);
          data[p * 4 + 1] = clamp(Math.round(fg[1]), 0, 255);
          data[p * 4 + 2] = clamp(Math.round(fg[2]), 0, 255);
          data[p * 4 + 3] = clamp(Math.round(af * 255), 0, 255);
          continue;
        }
      }
    }

    // Soften bright white specular reflection inside the clear glass base (y > 152) on dark bg
    // while keeping the curved bottom edge continuous and clean.
    if (kind === 'glass' && y > 152 && lo >= 190 && sat <= 24) {
      const a = clamp(Math.round(((250 - lum) / 85) * 165 + 35), 25, 200);
      data[p * 4] = 210;
      data[p * 4 + 1] = 200;
      data[p * 4 + 2] = 190;
      data[p * 4 + 3] = a;
      continue;
    }

    data[p * 4 + 3] = 255;
  }

  // Step 3: For tea glasses, also tame the harsh pure-white studio meniscus reflection (y 42..60)
  // by making near-white meniscus pixels semi-translucent warm cream so it blends naturally on dark.
  if (kind === 'glass') {
    for (let y = 42; y <= 60; y++) {
      for (let x = 50; x < w - 50; x++) {
        const p = y * w + x;
        if (data[p * 4 + 3] === 0) continue;
        const r = data[p * 4], g = data[p * 4 + 1], b = data[p * 4 + 2];
        const lo = Math.min(r, g, b);
        const hi = Math.max(r, g, b);
        if (lo >= 210 && (hi - lo) <= 32) {
          // Soft translucent tea-surface sheen instead of bright white oval.
          data[p * 4] = clamp(Math.round(r * 0.78), 0, 255);
          data[p * 4 + 1] = clamp(Math.round(g * 0.68), 0, 255);
          data[p * 4 + 2] = clamp(Math.round(b * 0.62), 0, 255);
          data[p * 4 + 3] = 175;
        }
      }
    }
  }
}

function toLvglC(symbol, file, png) {
  const { width: w, height: h, data } = png;
  const bytes = [];
  for (let p = 0; p < w * h; p++) {
    const r = data[p * 4], g = data[p * 4 + 1], b = data[p * 4 + 2], a = data[p * 4 + 3];
    const rgb565 = ((r >> 3) << 11) | ((g >> 2) << 5) | (b >> 3);
    bytes.push(rgb565 & 0xff, rgb565 >> 8, a);
  }
  const lines = [];
  for (let i = 0; i < bytes.length; i += 16) {
    lines.push('  ' + bytes.slice(i, i + 16).map((v) => '0x' + v.toString(16).padStart(2, '0')).join(', ') + ',');
  }
  const upper = symbol.toUpperCase();
  return `/*
 * GENERATED by tools/gen_images.mjs from assets/images/${file} - do not edit.
 * ${w}x${h}, LV_IMG_CF_TRUE_COLOR_ALPHA, 16-bit colour, LV_COLOR_16_SWAP=0 ([rgb565 lo, rgb565 hi, alpha]).
 */
#include "lvgl.h"

#ifndef LV_ATTRIBUTE_MEM_ALIGN
#define LV_ATTRIBUTE_MEM_ALIGN
#endif
#ifndef LV_ATTRIBUTE_IMG_${upper}
#define LV_ATTRIBUTE_IMG_${upper}
#endif

#if LV_COLOR_DEPTH != 16 || LV_COLOR_16_SWAP != 0
#error "${symbol}: generated for LV_COLOR_DEPTH 16 and LV_COLOR_16_SWAP 0"
#endif

static const LV_ATTRIBUTE_MEM_ALIGN LV_ATTRIBUTE_LARGE_CONST LV_ATTRIBUTE_IMG_${upper} uint8_t ${symbol}_map[] = {
${lines.join('\n')}
};

const lv_img_dsc_t ${symbol} = {
  .header.cf = LV_IMG_CF_TRUE_COLOR_ALPHA,
  .header.always_zero = 0,
  .header.reserved = 0,
  .header.w = ${w},
  .header.h = ${h},
  .data_size = ${w * h * 3},
  .data = ${symbol}_map,
};
`;
}

mkdirSync(OUT_DIR, { recursive: true });
const rows = [];
for (const img of IMAGES) {
  const src = PNG.sync.read(readFileSync(join(SRC_DIR, img.file)));
  keyForDarkBg(src, img.kind);
  const png = resample(src, TARGET);
  writeFileSync(join(OUT_DIR, `${img.symbol}.c`), toLvglC(img.symbol, img.file, png));
  if (PREVIEW_DIR) {
    mkdirSync(PREVIEW_DIR, { recursive: true });
    writePreview(png, img.preview, join(PREVIEW_DIR, `${img.symbol}.png`));
  }
  rows.push(`| \`${img.symbol}\` | \`assets/images/${img.file}\` | ${png.width}×${png.height} | dark-bg chroma key + white-matte decontamination, box-downscaled from ${src.width}×${src.height} | ${img.use} |`);
  console.log(`gen_images: ${img.symbol}.c (${png.width}x${png.height})`);
}

writeFileSync(join(OUT_DIR, 'README.md'), `# Generated images

**Do not edit the \`.c\` files.** Original PNGs in \`assets/images/\` are preserved untouched. Regenerate with (repo root):

\`\`\`sh
npm ci --prefix tools
node tools/gen_images.mjs
\`\`\`

Format: \`LV_IMG_CF_TRUE_COLOR_ALPHA\`, 16-bit RGB565 (\`LV_COLOR_16_SWAP=0\`) + 8-bit alpha, 3 bytes per pixel. One array per image (legacy bug B3). No logo (decisions D2).

| Symbol | Source | Size | Alpha / processing | Used for |
|---|---|---|---|---|
${rows.join('\n')}

Dark-background keying: chroma-aware border flood fill removes white background, JPEG blocks, and neutral drop shadows; white-matte colour decontamination recovers smooth alpha and interior foreground RGB along the silhouette; clear glass rims are converted to subtle translucent glass glints for dark halos.
`);
console.log('gen_images: README.md');
