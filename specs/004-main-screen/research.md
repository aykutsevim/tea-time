# Research: Main Screen

## R1 — One toolchain for asset generation: Node.js

- **Decision**: Fonts and images are both generated with Node.js scripts in `tools/` (`npm ci` installs pinned `lv_font_conv` and `pngjs`). Generated `.c` files are committed; `idf.py build` never runs the generators.
- **Rationale**: Node 24 is installed on this PC; `lv_font_conv` is Node-only anyway. No Python Pillow is available (system Python 3.15 and the IDF venv both lack it), and adding a second toolchain for images is unnecessary because a PNG decoder (`pngjs`, pure JS) plus a ~100-line C-array writer covers the need. Builds stay reproducible without Node.
- **Alternatives**: LVGL's `lv_img_conv` (Node, depends on native `canvas` — fragile on Windows); online converter (not reproducible); Python + Pillow (would need a venv and a second toolchain).

## R2 — Fonts

- **Decision**: Generate with `lv_font_conv --format lvgl --bpp 4 --no-compress --lv-include lvgl.h`:

  | Symbol | Source | Size | Ranges | Use |
  |---|---|---|---|---|
  | `font_inter_14` | Inter Regular | 14 | TR | small text, offsets, suffix, next line |
  | `font_inter_17` | Inter Regular + FontAwesome (`0xF04B` play) | 17 | TR + play | date, description, buttons |
  | `font_inter_13b` | Inter Bold | 13 | TR | chip caps, current footer label |
  | `font_inter_34b` | Inter Bold | 34 | TR | title |
  | `font_grotesk_26` | Space Grotesk SemiBold | 26 | `0x20,0x2D,0x30-0x3A` | header clock |
  | `font_grotesk_56` | Space Grotesk SemiBold | 56 | `0x20,0x2D,0x30-0x3A` | elapsed |
  | `font_icons_20` | FontAwesome 5 (LVGL's bundled `FontAwesome5-Solid+Brands+Regular.woff`) | 20 | `0xF013,0xF1EB,0xF071,0xF028,0xF026` | header icons (settings, wifi, warning, volume, mute) |

  TR = `0x20-0x7E,0xB0,0xC2,0xC7,0xD6,0xDC,0xE2,0xE7,0xF6,0xFC,0x11E,0x11F,0x130,0x131,0x15E,0x15F,0x2014,0x2192` (ui-spec §4). Footer clock times use `font_inter_14` digits (they are 13 px Space Grotesk in the design; one fewer font for ~1 px difference — documented deviation).
- **Rationale**: Sizes/weights from ui-spec §3.3 (D5), one weight per size. `--no-compress` keeps rendering fast (LVGL decompression costs CPU every redraw; flash is plentiful). `--lv-include lvgl.h` because the IDF LVGL component exposes `lvgl.h` directly. A separate icon font at 20 px matches the 20 px icon glyphs in ui-spec §1.1 instead of merging icons into the 17 px text font.
- **Font sources** (OFL 1.1, redistributable; committed to `tools/fonts/` with `OFL.txt` and `SOURCES.md` recording URL, version and SHA-256):
  - Inter static TTFs from the official `rsms/inter` GitHub release **v4.1** (`Inter-Regular.ttf`, `Inter-Bold.ttf`).
  - Space Grotesk static TTF from `floriankarsten/space-grotesk` release tag **2.0.0** (`SpaceGrotesk-SemiBold.ttf`; newest tag if 2.0.0 does not exist, recorded).
  - Pinning: exact tag, URL and SHA-256 per file in `tools/fonts/SOURCES.md`; `gen_fonts.mjs` refuses to run on a checksum mismatch, so regeneration on another PC is byte-identical.
  - FontAwesome: used from `managed_components/lvgl__lvgl/scripts/built_in_font/` (present after the first `idf.py build`; same file LVGL uses for `LV_SYMBOL_*`).
- **Fallback**: if a download is blocked, `gen_fonts.mjs` can be pointed at LVGL's bundled `Montserrat-Medium.ttf` (also OFL) for all text fonts; the UI code does not change (same symbols).
- **Size estimate**: ≈ 120 KB total (dominated by the 34 px and 56 px fonts).

## R3 — Generator pinning

- **Decision**: `tools/package.json` with exact versions; `package-lock.json` committed; `tools/node_modules/` git-ignored; scripts run with `node tools/gen_fonts.mjs` / `node tools/gen_images.mjs` from the repo root after `npm ci --prefix tools`.
- **Rationale**: Constitution IV spirit (pinned, reproducible third-party tools); a regeneration on another PC yields byte-identical `.c` files.

## R4 — Images: alpha keying and C array format

- **Decision**: `gen_images.mjs`:
  1. Decode PNG (`pngjs`).
  2. **Tea images** (`cay_demle`, `cay_acik`, `cay_standart`, `cay_zift`, 200×200, white background): flood-fill from the border over "near-white" pixels (`min(r,g,b) ≥ 235`), so white highlights *inside* the glass stay opaque. For filled pixels compute a soft alpha from distance to white, `a = clamp((255 − min(r,g,b)) × 255 / 20)`, and un-premultiply the colour against white to remove the fringe; pixels not reached by the fill keep `a = 255`.
  3. **Logo** (`rdc_partner_s`, 225×40, RGBA): use its own alpha.
  4. Write LVGL v8 `lv_img_dsc_t` with `LV_IMG_CF_TRUE_COLOR_ALPHA`, 16-bit colour, `LV_COLOR_16_SWAP=0` byte order: per pixel `[RGB565 low byte, high byte, alpha]`; `data_size = w × h × 3`; data array `const` with `LV_ATTRIBUTE_LARGE_CONST`.
  5. Output `components/ui/images/img_tea_idle.c`, `img_tea_brewing.c`, `img_tea_ready.c`, `img_tea_spoiled.c`, `img_logo.c` (one array per image — B3).
- **Size**: keep the source 200×200 (no resampling, no quality loss) inside the 240 px circle; ui-spec §1.2 says 196 px — a 2 px per side difference, documented as a deviation.
- **Fallback (D9)**: a Kconfig/theme switch to draw the circle white if keyed edges look poor on the device; the image arrays stay the same.
- **Rationale**: Deterministic, offline, no native modules; flood fill avoids punching holes in highlights; matches the v8 converter's byte layout.
- **Alternatives**: `CF_TRUE_COLOR` without alpha on a white circle (smaller, 80 KB each, but loses the coloured circle from the design); LVGL online converter (manual, not reproducible).

## R5 — Layout implementation

- **Decision**: Absolute positioning with `lv_obj_set_pos/size` per ui-spec §1 coordinates (fixed 800×480, no responsive layout), flex only inside the text column and the footer's 5 equal columns. Screen scrolling disabled on all containers. Styles are static `lv_style_t` objects created once in `ui_theme.c`; per-state colours applied by changing a small set of local style properties (chip bg/text, dot, bar indicator, circle bg, button bg, title colour).
- **Rationale**: The screen never changes size; absolute layout is predictable and cheap. Few, explicit style changes per state keep invalidation small.

## R6 — Refresh loop and threading

- **Decision**: `ui_main_create()` (called from `app_main` under `board_lvgl_lock`) builds the screen and starts one `lv_timer` with 250 ms period. The timer callback and the button callbacks run in the LVGL task (constitution III). `brew_timer` functions are plain, non-blocking reads/writes of a small struct guarded by a critical section (`portMUX`), so later non-LVGL callers (slice 07 resume) are safe.
- The callback keeps a cache `{state, elapsed_s_shown, remaining_min, progress_permille, footer fills[5]}` and touches a widget only when its value changed (B4, FR-010). With a 250 ms period the shown second changes at most 250 ms after the true second boundary, consistently (no skips: the elapsed value comes from the monotonic clock, not from counting ticks).
- **Optional perf log** (`CONFIG_TEA_UI_PERF_LOG`): measure the callback with `esp_timer_get_time()`, log max/avg once per minute.

## R7 — Thresholds in this slice

- **Decision**: `ui_main.c` takes thresholds from a static `brew_thresholds_t` initialised to `BREW_THRESHOLDS_DEFAULT_INIT`, or `{60,120,180,240}` when `CONFIG_TEA_FAST_THRESHOLDS=y` (default n). The value is validated with `brew_thresholds_valid()` at start-up (assert-log). Slice 04 replaces this with settings.

## R8 — Buttons and state cycling

- **Decision**: Start button → `brew_timer_start()` only when not running (also disabled via `LV_STATE_DISABLED`); Sıfırla → `brew_timer_reset()` only when running. After either, the callback forces an immediate refresh (calls the refresh function directly) so the change is visible in the same LVGL cycle (< 1 s, SC-002). Taps on disabled buttons produce no events in LVGL; the explicit checks guard against double events.
- `CONFIG_TEA_UI_FORCE_STATE` (debug, int 0–6, 0 = live): forces a state with sample elapsed values for visual comparison with the design (tasks phase 3); not in release.

## R9 — Removing slice 01 diagnostics

- **Decision**: Delete the touch readout, backlight test button and placeholder from `main/main.c`; keep the flash/partition and boot-time logs (useful, cheap). `main.c` keeps init order: NVS → event loop → netif → `board_init()` → under lock `ui_main_create()`. The first-frame log moves into `ui_main.c` (screen `LV_EVENT_DRAW_POST_END`, same technique as slice 01).
