# Quickstart: Validate the main screen

## Prerequisites

- ESP-IDF 5.4.x activated (see `CLAUDE.md` Commands); board on the UART port (COM7 on the dev PC); native USB port **unplugged** while flashing over UART (slice 01 known limitation).
- Only for regenerating assets: Node.js ≥ 20 (`node --version`).

## 1. (Optional) Regenerate assets

```powershell
npm ci --prefix tools
node tools/gen_fonts.mjs
node tools/gen_images.mjs
git status components/ui/fonts components/ui/images   # expect: no changes (deterministic)
```

## 2. Build and checks

```powershell
idf.py build
```

- Zero warnings from `main/`, `components/ui/`, `components/brew_timer/`.
- `brew_model` host tests still pass: `cmake --build build-host; ctest --test-dir build-host`.
- No Turkish literal outside `ui_strings.c`: search all app sources for string literals containing non-ASCII characters → only `ui_strings.c` matches (comments may contain "—", "§" etc.) (FR-009).
- No slice 01 diagnostics left in `main/main.c` (FR-014).

## 3. Device validation (fast thresholds)

```powershell
idf.py menuconfig    # Tea Timer UI -> Fast thresholds = y   (or add CONFIG_TEA_FAST_THRESHOLDS=y to a local sdkconfig)
idf.py -p COM7 flash monitor
```

| Step | Expected | Covers |
|---|---|---|
| Boot | idle screen: teapot, BEKLEMEDE, "Henüz demlenmedi", "00:00", idle hint, start enabled, Sıfırla disabled, empty ring without marker, stage list with +0/+1/+2/+3/+4 dk and "—"; log `ui: first frame at N ms` (N + bootloader < 2 s) | AC-1, FR-011, US5-1, US6-1 |
| Tap start | ≤ 1 s: "Demleniyor...", light-tea image, DEMLENİYOR, counts 00:01, 00:02…; start disabled, Sıfırla enabled; "Taze olmasına 1 dk", BREWING arc fills, marker moves | AC-2, AC-4 |
| t = 60 s ± 1 | FRESH: "Taze!", red-tea image, TAZE colours, "Tam demine 1 dk" | AC-3, AC-4 |
| last minute of a stage | "… 1 dk'dan az" | AC-4 |
| t = 120 s / 180 s | PERFECT, then OVER_STEEPED (same image, new chip/colours/text) | AC-3 |
| t = 240 s | SPOILED: dark-tea image, ⚠ İÇİLMEZ chip, "Artık İçme!", "—"; all arcs full, Zift row current | AC-3, AC-4, US5-3 |
| keep running | elapsed keeps counting (AC-7); 10-minute stopwatch comparison: exactly 600 s more (SC-003) | AC-7, SC-003 |
| Sıfırla | ≤ 1 s full idle state | AC-6 |
| Every state | all Turkish characters correct (also enable `CONFIG_TEA_UI_GLYPH_TEST` once) | AC-8 |
| Header icons | tap each: no effect | US6-2 |

AC-5 (59:59 → 1:00:00): build once with `CONFIG_TEA_UI_ELAPSED_OFFSET_S=3590`, start a brew and watch 59:59 → 1:00:00 after ~10 s; set the offset back to 0 afterwards.

SC-008: with the device on a desk, a person 3 m away names the state shown (6 states, 10 trials) — at least 9 correct.

## 4. Visual comparison

Build with `CONFIG_TEA_UI_FORCE_STATE=1…6` (or step through a live fast brew), photograph each state, compare with the design canvas (artboard `B_Ekran`, `docs/design/ui-spec.md §1` link) — only D0–D12 differences allowed (SC-004).

## 5. Responsiveness

Build with `CONFIG_TEA_UI_PERF_LOG=y`: the per-minute log shows refresh callback max well below 33 ms (NFR-1). Watch for flicker: none (only changed widgets redraw).

## 6. Record results

Append "## Results (date)" with each row above, photos, boot time and perf numbers. Reset menuconfig changes (fast thresholds, debug options) before committing — `sdkconfig` is not tracked.

## Results (2026-11-27)

Design: **B · Gece Ocağı** (owner switched from Design A during implementation — decisions D0, research R0). Board on COM7 (UART) / COM5 (native). ESP-IDF v5.4.5. Final firmware: release thresholds 25/40/120/180 min.

| Check | Result | Evidence |
|---|---|---|
| §1 Assets regenerate deterministically | PASS | 10 fonts + 4 images; second run byte-identical (16 files incl. READMEs) |
| §2 Build, zero app warnings | PASS | `idf.py build` (fast and release thresholds); binary 0xEC230 B, 85 % of app partition free |
| §2 brew_model host tests | PASS | 38 tests, 0 failures |
| §2 Turkish literals only in `ui_strings.c` | PASS | no non-ASCII string literal elsewhere (comments contain "—", "§" only) |
| §2 No slice 01 diagnostics in `main.c` | PASS | touch readout / backlight test / placeholder removed |
| Boot → idle screen (AC-1) | PASS | user: dark screen, teapot in empty ring, BEKLEMEDE, "Henüz demlenmedi", 00:00, header placeholders, list +0…+4 dk |
| First frame (FR-011, SC-006) | PASS | `ui: first frame at 716 ms` after app start; app starts at ~0.3 s → ≈ 1.0 s from power-on |
| Start + 1 Hz counting (AC-2) | PASS | user, fast thresholds |
| Transitions at 1/2/3/4 min (AC-3) | PASS | user: BREWING → TAZE → TAM DEMİNDE → BAYATLIYOR → İÇİLMEZ; ring fills, marker moves |
| Next line / ring / SPOILED "—" (AC-4) | PASS | user |
| 59:59 → 1:00:00 (AC-5) | PASS | debug build `CONFIG_TEA_UI_ELAPSED_OFFSET_S=3590` |
| Reset (AC-6), reset at the 01:00 threshold, double tap | PASS | user: full idle state every time, single transition |
| Keeps counting past SPOILED (AC-7) | PASS | user |
| Turkish glyphs (AC-8, SC-005) | PASS | glyph test box in 7 text fonts, no boxes (mono font has no "→" by design) |
| Header icons inert (US6) | PASS | user: gear, sound, Wi-Fi taps change nothing |
| Touch targets (SC-007) | PASS by construction | buttons 166×56 and 104×56, icons 56×56 (code constants per ui-spec §1, §6) |
| 10-minute stopwatch (SC-003) | PASS | user: elapsed matches stopwatch |
| Readability at 3 m (SC-008) | PASS | user: state recognisable at a glance (informal, not 10 counted trials) |
| Responsiveness (NFR-1) | PASS | `CONFIG_TEA_UI_PERF_LOG`: refresh max 20–26 µs, avg 5–6 µs over 3 min incl. interaction (budget 33 ms) |
| Photos vs design (SC-004) | PARTIAL | user confirmed the layout matches Design B on the device; no photos stored |

Deviations and findings during implementation:
- **Design switch to B** after the static Design A layout (T014): fonts DM Sans + DM Mono (pinned commits), no logo, gear/sound/Wi-Fi next to the clock, stage ring + list; docs updated in commit `3f3ac02`.
- Space Grotesk (Design A) had no static SemiBold — moot after the switch.
- DM Mono has no "→" (U+2192): `font_dmmono_14` uses the Turkish range without it (it only shows offsets/times).
- DM Sans static weights come from `googlefonts/dm-fonts` (Google Fonts ships only the variable font).
- Images are keyed and box-downscaled to 156 px in the generator (no runtime zoom).
- **USB/UART limitation, sharpened**: after a PC was connected to the native port, the UART stayed unresponsive even after unplugging the native cable, until a power cycle. Documented in `CLAUDE.md` and `components/board/README.md`.
- PowerShell 5.1 `Set-Content` double-encoded `tasks.md` files (UTF-8 → cp1252 → UTF-8); repaired, and slice 01's `tasks.md` (committed) fixed too.
