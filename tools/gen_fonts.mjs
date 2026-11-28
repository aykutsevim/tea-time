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
// DM Mono has no U+2192 (arrow); the mono font only shows offsets/times, so it uses TR without it.
const TR_MONO = TR.replace(',0x2192', '');
const FA_PLAY = '0xF04B';                                     // LV_SYMBOL_PLAY
const FA_ICONS = '0xF013,0xF1EB,0xF071,0xF028,0xF026';       // settings, wifi, warning, volume max, mute

// Design B · Gece Ocağı: DM Sans + DM Mono (docs/design/ui-spec.md §3.3, decisions D5)
const SRC = {
  sansRegular: 'DMSans-Regular.ttf',
  sansSemiBold: 'DMSans-SemiBold.ttf',
  sansBold: 'DMSans-Bold.ttf',
  monoMedium: 'DMMono-Medium.ttf',
};

// symbol, size, list of [font, range]
const FONTS = [
  ['font_dmsans_12b', 12, [[SRC.sansBold, TR]]],
  ['font_dmsans_14', 14, [[SRC.sansRegular, TR]]],
  ['font_dmsans_14b', 14, [[SRC.sansBold, TR]]],
  ['font_dmsans_15', 15, [[SRC.sansRegular, TR]]],
  ['font_dmsans_17sb', 17, [[SRC.sansSemiBold, TR], ['FA', FA_PLAY]]],
  ['font_dmsans_31b', 31, [[SRC.sansBold, TR]]],
  ['font_dmmono_14', 14, [[SRC.monoMedium, TR_MONO]]],
  ['font_dmmono_16', 16, [[SRC.monoMedium, DIGITS]]],
  ['font_dmmono_40', 40, [[SRC.monoMedium, DIGITS]]],
  ['font_dmmono_46', 46, [[SRC.monoMedium, DIGITS]]],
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

Sources and SHA-256: \`tools/fonts/SOURCES.md\` (DM Sans and DM Mono at pinned commits, all OFL 1.1). FontAwesome 5 comes from LVGL's
\`managed_components/lvgl__lvgl/scripts/built_in_font/\` (run \`idf.py build\` once first).

| Symbol | Font | Size | Glyphs | Used for (docs/design/ui-spec.md §3.3) |
|---|---|---|---|---|
| \`font_dmsans_12b\` | DM Sans Bold | 12 | Turkish range | chip |
| \`font_dmsans_14\` | DM Sans Regular | 14 | Turkish range | weekday, suffix, next line, list names |
| \`font_dmsans_14b\` | DM Sans Bold | 14 | Turkish range | current list name |
| \`font_dmsans_15\` | DM Sans Regular | 15 | Turkish range | description |
| \`font_dmsans_17sb\` | DM Sans SemiBold + FontAwesome play | 17 | Turkish range + \`LV_SYMBOL_PLAY\` | date, buttons |
| \`font_dmsans_31b\` | DM Sans Bold | 31 | Turkish range | title |
| \`font_dmmono_14\` | DM Mono Medium | 14 | Turkish range without → (not in DM Mono) | list offsets and times |
| \`font_dmmono_16\` | DM Mono Medium | 16 | space, \`-\`, \`0-9\`, \`:\` | header clock seconds |
| \`font_dmmono_40\` | DM Mono Medium | 40 | space, \`-\`, \`0-9\`, \`:\` | header clock |
| \`font_dmmono_46\` | DM Mono Medium | 46 | space, \`-\`, \`0-9\`, \`:\` | elapsed |
| \`font_icons_20\` | FontAwesome 5 | 20 | settings, wifi, warning, volume, mute | header icons, SPOILED warning |

Turkish range: \`${TR}\` (ASCII, °, Â Ç Ö Ü â ç ö ü, Ğ ğ İ ı Ş ş, — →).

## Exact commands

\`\`\`sh
${commands.join('\n')}
\`\`\`
`;
writeFileSync(join(OUT_DIR, 'README.md'), readme);
console.log('gen_fonts: README.md');
