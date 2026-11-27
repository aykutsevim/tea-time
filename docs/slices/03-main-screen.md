# Slice 03 — Main screen UI (M3)

**Feature short name:** `main-screen` · **Depends on:** 01, 02 · **Settle first:** [decisions.md](../product/decisions.md) D0–D12
**Goal:** the complete main screen from the design, in Turkish with correct glyphs, with working Start/Reset, live elapsed time, state text/colour/image, stage progress and footer timeline, using the default thresholds hard-wired.
**Requirements:** FR-1, FR-2, FR-3, FR-9, FR-10, FR-11, FR-12, FR-13; NFR-1, NFR-2; AC-1 … AC-8. Fixes B3, B4, B5, B6, B7, B10.

## `/speckit-specify` prompt

```text
Feature: the Tea Timer main screen — the one screen people in the office look at to know whether the tea in the pot is fresh.

Why: this is the product. The legacy screen was a leftover widgets demo with ASCII-only Turkish, hard-to-read colours and extra tabs. The new screen keeps only the timer, shows the brew state at a glance from across the room, and looks like the approved design.

Users and stories:
- P1 — As someone who just brewed tea, I tap the start button and the screen starts counting and shows "Demleniyor..." with the light-tea image (FR-9, FR-11).
- P1 — As anyone walking by, I see from the colour, image, chip and title whether the tea is brewing, fresh, perfect, over-steeped or spoiled, and how long until the next stage (FR-1, FR-3, FR-13).
- P1 — As the person emptying the pot, I tap Sıfırla and the screen returns to idle immediately (FR-10).
- P2 — I can read every Turkish character correctly (ş ğ ı İ ç ö ü â, Ş Ğ Ç Ö Ü) (AC-8).
- P2 — I see the whole brew timeline at the bottom: five stages, which one is current, and how far along each is.

Screen content and states:
- Layout, colours, sizes and per-state values: docs/design/ui-spec.md (derived from the approved Design A). Conflicts between design and specs are resolved in docs/product/decisions.md — use the defaults there (start button disabled while brewing, spec elapsed format, spec "next" texts, logo in header, gear/mute/Wi-Fi icons present).
- State texts and images: docs/product/functional-spec.md §2. UI-state table (image, status colour, progress bar, next label, button enablement): docs/design/ui-spec.md §2. All visible strings come from one string table.
- Elapsed: "MM:SS" under 1 h, "H:MM:SS" from 1 h, 00:00 when idle, updates once per second without jitter, keeps counting past SPOILED, capped at 99:59:59 (FR-11, FR-12, AC-1, AC-5, AC-7).
- Header: date area shows the not-synced placeholder ("--:--" and "Saat senkronize edilmedi") in this slice — the real clock arrives in a later feature. Gear, mute and Wi-Fi icons are visible with 56×56 touch areas but do nothing yet (they get behaviour in later features). The Wi-Fi icon shows the "not configured" look.
- Thresholds are the defaults 25/40/120/180 min in this slice (configurable later). For testing, a build-time option may shorten them to 1/2/3/4 min.
- Touch targets at least 48×48 px (docs/design/ui-spec.md §6).

Acceptance: AC-1 to AC-8 in docs/product/acceptance-criteria.md. The screen stays responsive (NFR-1) and the first frame appears within 2 s of power-on (NFR-2).

Out of scope: saving settings, the settings overlay, sound, Wi-Fi, real clock, brew resume after reboot, image fade animation.
```

## `/speckit-plan` prompt

```text
Implementation plan for main-screen:

Components (docs/design/technical-spec.md §3):
- components/ui/: ui_main.c/.h (screen build + refresh), ui_strings.c/.h (all Turkish texts: state titles, descriptions, chips, next-line formats, button labels, footer stage names, placeholders), ui_theme.c/.h (colour tokens and per-state bar/deep/soft from docs/design/ui-spec.md §3.1–3.2, lv_style_t objects), fonts/, images/.
- components/brew_timer/ (or inside ui, as technical-spec §4.2 allows — prefer a tiny separate component so slices 04/07 can extend it without touching UI): running flag, start_mono_us from esp_timer_get_time() (int64 µs), elapsed_s = (now − start)/1e6 clamped to uint32; brew_timer_start(), brew_timer_reset(), brew_timer_elapsed_s(), brew_timer_running(). No NVS in this slice. No LVGL include.
- main.c: after board_init, under the LVGL lock call ui_main_create(). Remove the slice-01 placeholder/touch diagnostic.

Rendering rules:
- One lv_timer at 250 ms recomputes elapsed and state via brew_model and updates widgets ONLY when the value changes (cache last second, last state, last progress permille, last remaining minutes) — fixes B4. State change updates chip, title, description, colours (via style swap), image and button enablement in one place.
- Widget handles are file-static (B6). snprintf with PRIu32 (B5).
- Layout with LVGL 8 flex/grid at fixed 800×480 coordinates per docs/design/ui-spec.md §1. Buttons: lv_btn with LV_STATE_DISABLED styling. Stage bar and footer bars: lv_bar (range 0–1000). Image in a circle: lv_obj with radius LV_RADIUS_CIRCLE, bg = state soft, child lv_img.
- Header icons: lv_btn (transparent, 56×56) with an lv_label using LV_SYMBOL_SETTINGS / LV_SYMBOL_MUTE or LV_SYMBOL_VOLUME_MAX / LV_SYMBOL_WIFI from the merged custom font; callbacks are stubs in this slice.

Fonts (decisions D5; docs/design/ui-spec.md §4):
- Generate with `npx lv_font_conv` at bpp 4, --format lvgl, --no-compress or compress per flash budget: Inter Regular 14, Inter Regular 17 (merged with FontAwesome symbols 0xF1EB,0xF071,0xF013,0xF00C,0xF00D,0xF067,0xF068,0xF028,0xF026), Inter Bold 13 (chip caps), Inter Bold 34 (title), Space Grotesk SemiBold 26 and 56 (range 0x2D,0x30-0x3A). TR range from ui-spec §4 for Inter fonts.
- Output components/ui/fonts/font_<family>_<size>.c, declared in ui_fonts.h. Put source TTFs (OFL) and LICENSE files in tools/fonts/, and the exact command lines in components/ui/fonts/README.md plus a script tools/gen_fonts.(ps1|sh).
- Add a hidden debug string test (all TR glyphs) used for the AC-8 check.

Images (decision D9; assets/README.md):
- Source PNGs from assets/images/. Script tools/gen_images.(py|ps1) that (1) alpha-keys the near-white background of the four tea images with a soft edge (Pillow), (2) converts them to LVGL v8 C arrays with LV_IMG_CF_TRUE_COLOR_ALPHA at 16-bit, no swap (lv_img_conv via npx, or a small Python converter that writes the v8 lv_img_dsc_t format), (3) converts rdc_partner_s.png the same way. Symbols img_tea_idle, img_tea_brewing, img_tea_ready, img_tea_spoiled, img_logo; mapping in components/ui/images/README.md. Exactly one array per image (B3). Do not use docs/legacy/lvgl8_c_arrays/ (cay_acik there is posterised).
- Image size 196×196 in the 240 circle: either scale the PNGs to 196 in the script (preferred, no runtime zoom) or keep 200 and accept 2 px overflow inside the circle.

Config:
- Kconfig option CONFIG_TEA_FAST_THRESHOLDS (default n) → thresholds 60/120/180/240 s for testing.
- Memory: images ≈ 4 × 115 KB + logo in flash rodata (CONFIG_SPIRAM_RODATA already on); fonts estimate in research.md.

Testing:
- Host: brew_model tests still pass.
- Device (quickstart.md): AC-1…AC-8 run with CONFIG_TEA_FAST_THRESHOLDS=y; measure the refresh timer's cost with esp_timer timestamps (log once per minute) to show it stays well under 33 ms (NFR-1).
```

## Notes for tasks / implement
- Generate fonts and images in their own phase, commit the generator scripts **and** the generated `.c` files (so builds don't need Node/Python).
- Build the static layout first with each state forced via a debug Kconfig, screenshot or photograph each, compare with the design, then wire the timer.
- Keep strings out of `ui_main.c`: `/speckit-analyze` should flag any Turkish literal outside `ui_strings.c`.

## Done when
- AC-1 … AC-8 pass on the device with fast thresholds; photos of all six states saved under `specs/NNN-main-screen/` and compared against the design canvas.
- `idf.py build` zero warnings in app components.
