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
- No Turkish literal outside `ui_strings.c`: search `components/ui/*.c` and `main/*.c` for non-ASCII characters → only `ui_strings.c` matches (FR-009).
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
