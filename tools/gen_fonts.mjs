#!/usr/bin/env node
// Generates the LVGL 8 fonts for components/ui from pinned sources (specs/004-main-screen/research.md R2).
// Usage (repo root): npm ci --prefix tools && node tools/gen_fonts.mjs
// Output: components/ui/fonts/<symbol>.c (symbol = file name) and components/ui/fonts/README.md

import { createHash } from 'node:crypto';
import { execFileSync } from 'node:child_process';
import { existsSync, mkdirSync, readFileSync, writeFileSync } from 'node:fs';
import { dirname, join, relative } from 'node:path';
import { fileURLToPath } from 'node:url';

const ROOT = join(dirname(fileURLToPath(import.meta.url)), '..');
const FONTS_DIR = join(ROOT, 'tools', 'fonts');
const OUT_DIR = join(ROOT, 'components', 'ui', 'fonts');
const LV_FONT_CONV = join(ROOT, 'tools', 'node_modules', 'lv_font_conv', 'lv_font_conv.js');
const FA_WOFF = join(ROOT, 'managed_components', 'lvgl__lvgl', 'scripts', 'built_in_font',
                     'FontAwesome5-Solid+Brands+Regular.woff');

// Turkish text range (docs/design/ui-spec.md §4)
const TR = '0x20-0x7E,0xB0,0xC2,0xC7,0xD6,0xDC,0xE2,0xE7,0xF6,0xFC,0x11E,0x11F,0x130,0x131,0x15E,0x15F,0x2014,0x2192';
const DIGITS = '0x20,0x2D,0x30-0x3A';
const FA_PLAY = '0xF04B';                                     // LV_SYMBOL_PLAY
const FA_ICONS = '0xF013,0xF1EB,0xF071,0xF028,0xF026';       // settings, wifi, warning, volume max, mute

const SRC = {
  interRegular: 'Inter-Regular.ttf',
  interBold: 'Inter-Bold.ttf',
  groteskBold: 'SpaceGrotesk-Bold.ttf',
};

// symbol, size, list of [font, range]
const FONTS = [
  ['font_inter_14', 14, [[SRC.interRegular, TR]]],
  ['font_inter_17', 17, [[SRC.interRegular, TR], ['FA', FA_PLAY]]],
  ['font_inter_13b', 13, [[SRC.interBold, TR]]],
  ['font_inter_34b', 34, [[SRC.interBold, TR]]],
  ['font_grotesk_26', 26, [[SRC.groteskBold, DIGITS]]],
  ['font_grotesk_56', 56, [[SRC.groteskBold, DIGITS]]],
  ['font_icons_20', 20, [['FA', FA_ICONS]]],
];

function fail(msg) {
  console.error(`gen_fonts: ${msg}`);
  process.exit(1);
}

// Expected SHA-256 values from tools/fonts/SOURCES.md
function expectedHashes() {
  const md = readFileSync(join(FONTS_DIR, 'SOURCES.md'), 'utf8');
  const map = {};
  for (const m of md.matchAll(/^\| `([^`]+\.ttf)` \|.*\| `([0-9a-f]{64})` \|$/gm)) {
    map[m[1]] = m[2];
  }
  return map;
}

function verifySources() {
  const hashes = expectedHashes();
  for (const file of Object.values(SRC)) {
    const path = join(FONTS_DIR, file);
    if (!existsSync(path)) fail(`missing ${relative(ROOT, path)}`);
    const want = hashes[file];
    if (!want) fail(`no SHA-256 for ${file} in tools/fonts/SOURCES.md`);
    const got = createHash('sha256').update(readFileSync(path)).digest('hex');
    if (got !== want) fail(`SHA-256 mismatch for ${file}: ${got} != ${want}`);
  }
  if (!existsSync(FA_WOFF)) fail(`missing ${relative(ROOT, FA_WOFF)} - run "idf.py build" once to fetch LVGL`);
  if (!existsSync(LV_FONT_CONV)) fail('lv_font_conv not installed - run "npm ci --prefix tools"');
}

function argsFor(symbol, size, parts) {
  const args = ['--format', 'lvgl', '--bpp', '4', '--no-compress', '--lv-include', 'lvgl.h', '--size', String(size)];
  for (const [font, range] of parts) {
    const path = font === 'FA' ? FA_WOFF : join(FONTS_DIR, font);
    args.push('--font', relative(ROOT, path).replaceAll('\\', '/'), '--range', range);
  }
  args.push('-o', relative(ROOT, join(OUT_DIR, `${symbol}.c`)).replaceAll('\\', '/'));
  return args;
}

verifySources();
mkdirSync(OUT_DIR, { recursive: true });

const commands = [];
for (const [symbol, size, parts] of FONTS) {
  const args = argsFor(symbol, size, parts);
  execFileSync(process.execPath, [LV_FONT_CONV, ...args], { cwd: ROOT, stdio: 'inherit' });
  // lv_font_conv writes its own command line (with absolute paths) into the header comment;
  // normalise it so the output does not depend on the machine.
  const out = join(OUT_DIR, `${symbol}.c`);
  const text = readFileSync(out, 'utf8').replace(/^ \* Opts: .*$/m, ` * Opts: lv_font_conv ${args.join(' ')}`);
  writeFileSync(out, text);
  commands.push(`npx lv_font_conv ${args.join(' ')}`);
  console.log(`gen_fonts: ${symbol}.c`);
}

const readme = `# Generated fonts

**Do not edit the \`.c\` files.** Regenerate with (repo root):

\`\`\`sh
npm ci --prefix tools
node tools/gen_fonts.mjs
\`\`\`

Sources and SHA-256: \`tools/fonts/SOURCES.md\` (Inter v4.1, Space Grotesk 2.0.0, all OFL 1.1). FontAwesome 5 comes from LVGL's
\`managed_components/lvgl__lvgl/scripts/built_in_font/\` (run \`idf.py build\` once first).

| Symbol | Font | Size | Glyphs | Used for (docs/design/ui-spec.md §3.3) |
|---|---|---|---|---|
| \`font_inter_14\` | Inter Regular | 14 | Turkish range | small text, suffix, next line, footer |
| \`font_inter_17\` | Inter Regular + FontAwesome play | 17 | Turkish range + \`LV_SYMBOL_PLAY\` | date, description, buttons |
| \`font_inter_13b\` | Inter Bold | 13 | Turkish range | chip, current footer stage |
| \`font_inter_34b\` | Inter Bold | 34 | Turkish range | title |
| \`font_grotesk_26\` | Space Grotesk Bold | 26 | space, \`-\`, \`0-9\`, \`:\` | header clock |
| \`font_grotesk_56\` | Space Grotesk Bold | 56 | space, \`-\`, \`0-9\`, \`:\` | elapsed |
| \`font_icons_20\` | FontAwesome 5 | 20 | settings, wifi, warning, volume, mute | header icons |

Turkish range: \`${TR}\` (ASCII, °, Â Ç Ö Ü â ç ö ü, Ğ ğ İ ı Ş ş, — →).

## Exact commands

\`\`\`sh
${commands.join('\n')}
\`\`\`
`;
writeFileSync(join(OUT_DIR, 'README.md'), readme);
console.log('gen_fonts: README.md');
