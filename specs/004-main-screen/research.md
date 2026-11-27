# Research: Main Screen

## R1 — One toolchain for asset generation: Node.js

- **Decision**: Fonts and images are both generated with Node.js scripts in `tools/` (`npm ci` installs pinned `lv_font_conv` and `pngjs`). Generated `.c` files are committed; `idf.py build` never runs the generators.
- **Rationale**: Node 24 is installed on this PC; `lv_font_conv` is Node-only anyway. No Python Pillow is available (system Python 3.15 and the IDF venv both lack it), and adding a second toolchain for images is unnecessary because a PNG decoder (`pngjs`, pure JS) plus a ~100-line C-array writer covers the need. Builds stay reproducible without Node.
- **Alternatives**: LVGL's `lv_img_conv` (Node, depends on native `canvas` — fragile on Windows); online converter (not reproducible); Python + Pillow (would need a venv and a second toolchain).

## R0 — Design switch to Design B (2026-11-27)

- **Decision**: During implementation (after the static Design A layout was built, T014) the owner chose **Design B · Gece Ocağı** (dark): DM Sans + DM Mono, no logo, gear/sound/Wi-Fi next to the clock (decisions D0, D2, D3, D5, D8–D11 updated; ui-spec §1–§3 rewritten). R2, R4 and R5 below describe Design B; the Inter/Space Grotesk fonts and the Design A layout were replaced. Spec-driven choices stay: start disabled while brewing (D1), MM:SS elapsed (D6), spec "next" texts (D7).

## R2 — Fonts

- **Decision**: Generate with `lv_font_conv --format lvgl --bpp 4 --no-compress --lv-include lvgl.h` (ui-spec §3.3, D5):

  | Symbol | Source | Size | Ranges | Use |
  |---|---|---|---|---|
  | `font_dmsans_12b` | DM Sans Bold | 12 | TR | chip |
  | `font_dmsans_14` | DM Sans Regular | 14 | TR | weekday, suffix, next line, list names |
  | `font_dmsans_14b` | DM Sans Bold | 14 | TR | current list name |
  | `font_dmsans_15` | DM Sans Regular | 15 | TR | description |
  | `font_dmsans_17sb` | DM Sans SemiBold + FontAwesome `0xF04B` (play) | 17 | TR + play | date, buttons |
  | `font_dmsans_31b` | DM Sans Bold | 31 | TR | title |
  | `font_dmmono_14` | DM Mono Medium | 14 | TR | list offsets ("+25 dk", "şimdi") and times |
  | `font_dmmono_40` | DM Mono Medium | 40 | `0x20,0x2D,0x30-0x3A` | header clock |
  | `font_dmmono_46` | DM Mono Medium | 46 | `0x20,0x2D,0x30-0x3A` | elapsed |
  | `font_icons_20` | FontAwesome 5 (LVGL's bundled woff) | 20 | `0xF013,0xF1EB,0xF071,0xF028,0xF026` | header icons, SPOILED warning |

  TR = `0x20-0x7E,0xB0,0xC2,0xC7,0xD6,0xDC,0xE2,0xE7,0xF6,0xFC,0x11E,0x11F,0x130,0x131,0x15E,0x15F,0x2014,0x2192` (ui-spec §4).
- **Font sources** (OFL 1.1; files, licenses, URLs and SHA-256 in `tools/fonts/SOURCES.md`):
  - DM Sans Regular / SemiBold / Bold static TTFs from `googlefonts/dm-fonts` at commit `4412393b7d2d…` (`Sans/fonts/ttf/`). Google Fonts itself only ships the variable font, which `lv_font_conv` cannot instance.
  - DM Mono Medium from `google/fonts` at commit `986a8089ce76…` (`ofl/dmmono/`).
  - FontAwesome: `managed_components/lvgl__lvgl/scripts/built_in_font/` (present after the first `idf.py build`).
- **Rationale**: one font per role at the design sizes (buttons 17 instead of 16, list offsets 14 instead of 13 — ≤ 1 px differences, one fewer font each); `--no-compress` for render speed; pinned commits make regeneration byte-identical.
- **Fallback**: LVGL's bundled Montserrat (OFL) if a download is ever blocked; symbol names stay the same.

## R3 — Generator pinning

- **Decision**: `tools/package.json` with exact versions; `package-lock.json` committed; `tools/node_modules/` git-ignored; scripts run with `node tools/gen_fonts.mjs` / `node tools/gen_images.mjs` from the repo root after `npm ci --prefix tools`.
- **Rationale**: Constitution IV spirit (pinned, reproducible third-party tools); a regeneration on another PC yields byte-identical `.c` files.

## R4 — Images: alpha keying, scaling and C array format

- **Decision**: `gen_images.mjs`:
  1. Decode PNG (`pngjs`).
  2. **Tea images** (`cay_demle`, `cay_acik`, `cay_standart`, `cay_zift`, 200×200, white background): flood-fill from the border over pixels with `min(r,g,b) ≥ 235` so white highlights inside the glass stay opaque; filled pixels and their direct neighbours get `a = clamp((255 − min(r,g,b)) × 255 / 20)` and are un-premultiplied against white (no light fringe on the dark halo).
  3. **Downscale to 156×156** (ui-spec §1.1, D9) with an area-average (box) filter on premultiplied colour, so edges stay clean and the result is deterministic.
  4. Write LVGL v8 `lv_img_dsc_t`, `LV_IMG_CF_TRUE_COLOR_ALPHA`, 16-bit colour, `LV_COLOR_16_SWAP=0`: per pixel `[rgb565 lo, rgb565 hi, alpha]`; `const` with `LV_ATTRIBUTE_LARGE_CONST`.
  5. Outputs `components/ui/images/img_tea_idle.c`, `img_tea_brewing.c`, `img_tea_ready.c`, `img_tea_spoiled.c` (one array per image — B3). **No logo** (D2, Q6): `img_logo.c` is no longer generated.
  6. `--preview <dir>` writes each result composited on its state `halo` colour for visual checks.
- **Size**: 156 × 156 × 3 B ≈ 73 KB per image, ≈ 292 KB total.
- **Alternatives**: runtime `lv_img_set_zoom` (costs CPU on every redraw, blurrier); `CF_TRUE_COLOR` without alpha (would show a white square on the dark halo).

## R5 — Layout implementation

- **Decision**: Absolute positions per ui-spec §1 (Design B): left column with the ring box at (34, 63) 280×280, halo 180 centred, buttons at y 365; right column x 352–776 with header row (y 24–86), text block, and the 5-row stage list bottom-aligned at y 456. Flex only inside the text column and inside list rows. No scrolling anywhere.
- **Ring**: 5 `lv_arc` widgets (one per stage), each 260×260 (outer radius 130, arc width 12 → centre radius 124), background angles `270° + i·72° + 2°` … `+70°` (LVGL angles: 0° = 3 o'clock, clockwise), value range 0–1000 drawn from the start angle; background arc in stage `dim`, indicator in stage `bar`; knob removed, not clickable. The **marker** is a 22×22 circle object positioned with `lv_trigo_sin/cos` at the overall angle `(stage_index + progress/1000) × 72°` from 12 o'clock; hidden when idle.
- **Stage list**: 5 row containers (424×25, radius 8, pad 0 10, flex row): dot (10×10, border 2), name (flex-grow 1), offset (DM Mono 14), time (50 px, right-aligned). Current row gets bg `row_hi`.
- **Rationale**: arcs give the ring natively in LVGL 8 with cheap partial redraws (only the changed arc invalidates); absolute layout fits the fixed 800×480 screen.

## R6 — Refresh loop and threading

- **Decision**: `ui_main_create()` (called from `app_main` under `board_lvgl_lock`) builds the screen and starts one `lv_timer` with 250 ms period. The timer callback and the button callbacks run in the LVGL task (constitution III). `brew_timer` functions are plain, non-blocking reads/writes of a small struct guarded by a critical section (`portMUX`), so later non-LVGL callers (slice 07 resume) are safe.
- The callback keeps a cache `{state, elapsed_s_shown, remaining_min, progress_permille, stage_fill[5], stage_role[5]}` and touches a widget only when its value changed (B4, FR-010). With a 250 ms period the shown second changes at most 250 ms after the true second boundary, consistently (no skips: the elapsed value comes from the monotonic clock, not from counting ticks).
- **Optional perf log** (`CONFIG_TEA_UI_PERF_LOG`): measure the callback with `esp_timer_get_time()`, log max/avg once per minute.

## R7 — Thresholds in this slice

- **Decision**: `ui_main.c` takes thresholds from a static `brew_thresholds_t` initialised to `BREW_THRESHOLDS_DEFAULT_INIT`, or `{60,120,180,240}` when `CONFIG_TEA_FAST_THRESHOLDS=y` (default n). The value is validated with `brew_thresholds_valid()` at start-up (assert-log). Slice 04 replaces this with settings.

## R8 — Buttons and state cycling

- **Decision**: Start button → `brew_timer_start()` only when not running (also disabled via `LV_STATE_DISABLED`); Sıfırla → `brew_timer_reset()` only when running. After either, the callback forces an immediate refresh (calls the refresh function directly) so the change is visible in the same LVGL cycle (< 1 s, SC-002). Taps on disabled buttons produce no events in LVGL; the explicit checks guard against double events.
- `CONFIG_TEA_UI_FORCE_STATE` (debug, int 0–6, 0 = live): forces a state with sample elapsed values for visual comparison with the design (tasks phase 3); not in release.

## R9 — Removing slice 01 diagnostics

- **Decision**: Delete the touch readout, backlight test button and placeholder from `main/main.c`; keep the flash/partition and boot-time logs (useful, cheap). `main.c` keeps init order: NVS → event loop → netif → `board_init()` → under lock `ui_main_create()`. The first-frame log moves into `ui_main.c` (screen `LV_EVENT_DRAW_POST_END`, same technique as slice 01).
