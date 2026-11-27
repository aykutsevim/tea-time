#!/usr/bin/env node
// Converts the tea images in assets/images/ into LVGL 8 C image arrays (156x156, Design B) for components/ui (specs/004-main-screen/research.md R4).
// Usage (repo root): npm ci --prefix tools && node tools/gen_images.mjs
//
// Tea images (white background): the background is removed by a flood fill from the image border over
// near-white pixels, so white highlights inside the glass stay opaque; filled pixels get a soft alpha and
// are un-premultiplied against white to avoid a light fringe. The logo keeps its own alpha.
// Format: LV_IMG_CF_TRUE_COLOR_ALPHA, 16-bit colour, LV_COLOR_16_SWAP = 0 -> [rgb565 lo, rgb565 hi, alpha].

import { mkdirSync, readFileSync, writeFileSync } from 'node:fs';
import { dirname, join } from 'node:path';
import { fileURLToPath } from 'node:url';
import pngjs from 'pngjs';

const { PNG } = pngjs;
const ROOT = join(dirname(fileURLToPath(import.meta.url)), '..');
const SRC_DIR = join(ROOT, 'assets', 'images');
const OUT_DIR = join(ROOT, 'components', 'ui', 'images');

const NEAR_WHITE = 235;   // min(r,g,b) >= this counts as background for the flood fill
const SOFT_RANGE = 20;    // alpha ramps from 0 to 255 over the last 20 levels below white

// Design B · Gece Ocağı (decisions D9): images 156x156 on a dark halo circle; no logo (D2).
const TARGET = 156;
// preview: halo colour of the state (ui-spec §3.1) used by --preview
const IMAGES = [
  { symbol: 'img_tea_idle', file: 'cay_demle.png', key: true, use: 'IDLE (teapot)', preview: [0x21, 0x1b, 0x17] },
  { symbol: 'img_tea_brewing', file: 'cay_acik.png', key: true, use: 'BREWING (light tea)', preview: [0x2a, 0x20, 0x17] },
  { symbol: 'img_tea_ready', file: 'cay_standart.png', key: true, use: 'FRESH / PERFECT / OVER_STEEPED (red tea)', preview: [0x2b, 0x1c, 0x15] },
  { symbol: 'img_tea_spoiled', file: 'cay_zift.png', key: true, use: 'SPOILED (dark tea)', preview: [0x3a, 0x1d, 0x1f] },
];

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

const clamp = (v, lo, hi) => (v < lo ? lo : v > hi ? hi : v);

function keyBackground(png) {
  const { width: w, height: h, data } = png;
  const visited = new Uint8Array(w * h);
  const isNearWhite = (i) => Math.min(data[i * 4], data[i * 4 + 1], data[i * 4 + 2]) >= NEAR_WHITE;
  const stack = [];
  for (let x = 0; x < w; x++) { stack.push(x, (h - 1) * w + x); }
  for (let y = 0; y < h; y++) { stack.push(y * w, y * w + w - 1); }
  while (stack.length) {
    const p = stack.pop();
    if (visited[p] || !isNearWhite(p)) continue;
    visited[p] = 1;
    const x = p % w;
    const y = (p - x) / w;
    if (x > 0) stack.push(p - 1);
    if (x < w - 1) stack.push(p + 1);
    if (y > 0) stack.push(p - w);
    if (y < h - 1) stack.push(p + w);
  }
  // Pixels next to the filled area also get the soft edge (anti-aliased border of the object).
  const edge = new Uint8Array(w * h);
  for (let p = 0; p < w * h; p++) {
    if (visited[p]) continue;
    const x = p % w;
    const y = (p - x) / w;
    if ((x > 0 && visited[p - 1]) || (x < w - 1 && visited[p + 1]) ||
        (y > 0 && visited[p - w]) || (y < h - 1 && visited[p + w])) {
      edge[p] = 1;
    }
  }
  for (let p = 0; p < w * h; p++) {
    if (!visited[p] && !edge[p]) { data[p * 4 + 3] = 255; continue; }
    const r = data[p * 4], g = data[p * 4 + 1], b = data[p * 4 + 2];
    const a = clamp(Math.round(((255 - Math.min(r, g, b)) * 255) / SOFT_RANGE), 0, 255);
    data[p * 4 + 3] = a;
    if (a > 0 && a < 255) {
      // un-premultiply against white: c = (c_obs - 255 * (1 - a)) / a
      const af = a / 255;
      for (let c = 0; c < 3; c++) {
        data[p * 4 + c] = clamp(Math.round((data[p * 4 + c] - 255 * (1 - af)) / af), 0, 255);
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
  if (img.key) keyBackground(src);
  const png = resample(src, TARGET);
  writeFileSync(join(OUT_DIR, `${img.symbol}.c`), toLvglC(img.symbol, img.file, png));
  if (PREVIEW_DIR) {
    mkdirSync(PREVIEW_DIR, { recursive: true });
    writePreview(png, img.preview, join(PREVIEW_DIR, `${img.symbol}.png`));
  }
  rows.push(`| \`${img.symbol}\` | \`assets/images/${img.file}\` | ${png.width}×${png.height} | background keyed (flood fill + soft edge), box-downscaled from ${src.width}×${src.height} | ${img.use} |`);
  console.log(`gen_images: ${img.symbol}.c (${png.width}x${png.height})`);
}

writeFileSync(join(OUT_DIR, 'README.md'), `# Generated images

**Do not edit the \`.c\` files.** Regenerate with (repo root):

\`\`\`sh
npm ci --prefix tools
node tools/gen_images.mjs
\`\`\`

Format: \`LV_IMG_CF_TRUE_COLOR_ALPHA\`, 16-bit RGB565 (\`LV_COLOR_16_SWAP=0\`) + 8-bit alpha, 3 bytes per pixel. One array per image (legacy bug B3). No logo (decisions D2).

| Symbol | Source | Size | Alpha / processing | Used for |
|---|---|---|---|---|
${rows.join('\n')}

Background keying (tea images): flood fill from the border over pixels with \`min(r,g,b) >= ${NEAR_WHITE}\`; filled pixels and their
direct neighbours get \`alpha = clamp((255 - min(r,g,b)) * 255 / ${SOFT_RANGE})\` and are un-premultiplied against white.
White highlights inside the object are not connected to the border and stay opaque.
`);
console.log('gen_images: README.md');
