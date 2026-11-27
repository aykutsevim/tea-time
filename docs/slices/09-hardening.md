# Slice 09 — Hardening and release (M8)

**Feature short name:** `hardening` · **Depends on:** all previous slices
**Goal:** a release-quality v1.0.0: zero warnings, every acceptance criterion passed on the device and recorded, legacy bugs confirmed gone, and a README that lets someone else build and flash it.
**Requirements:** NFR-1 … NFR-5; AC-1 … AC-36 (full run), especially AC-26 … AC-30; legacy bugs B1 … B14.

## `/speckit-specify` prompt

```text
Feature: v1.0.0 release hardening for the Tea Timer.

Why: each earlier feature was checked on its own. Before handing the device to the office, the whole product must pass every acceptance criterion together, build cleanly on another machine, and be documented.

Outcomes:
- P1 — All acceptance criteria AC-1 … AC-36 in docs/product/acceptance-criteria.md pass on the real device in one run of the final firmware, with results recorded (pass/fail, date, notes, photos where visual).
- P1 — App components build with zero warnings at -Wall -Wextra (AC-27); host tests pass (AC-26); boot to first frame under 2 s (AC-28); no storage writes while idle or brewing over a 1-hour observation (AC-29); the graphics library is unmodified and no demo code is compiled (AC-30).
- P1 — None of the legacy bugs B1–B14 (docs/legacy/legacy-analysis.md §5) is present, each with a one-line evidence note.
- P1 — The screen stays responsive under combined load: brewing + Wi-Fi reconnecting + web page polling + buzzer alert (NFR-1).
- P2 — A repository README explains hardware (including buzzer wiring), toolchain setup, build, flash, host tests, first-time Wi-Fi setup, the web page, and how to regenerate fonts and images.
- P3 — If time allows: 300 ms image fade on state change (decision D12), and a performance-monitor build option for debugging.
- Firmware version set to 1.0.0 and visible on the web page.

Out of scope: new features, OTA, dark theme (Design B).
```

## `/speckit-plan` prompt

```text
Implementation plan for hardening:

- Audit: grep for lv_* calls outside components/ui and the LVGL task (constitution III), Turkish literals outside ui_strings.c / web strings, -Wno-format, non-static widget handles, TAG in headers, nvs_set_* call sites (all must be user-action paths, each logged). Record findings in research.md and fix.
- Build: clean build from a fresh clone on Windows and Linux (or CI via GitHub Actions with espressif/esp-idf-ci-action pinned to 5.4.x running idf.py build + host tests); fail on any warning in app components.
- Stress: a script that polls /api/status every 500 ms while toggling Wi-Fi (router off/on) during a brew with fast thresholds; log max UI lv_timer interval and LVGL render time (lv_disp refr time) to show < 33 ms and no gap > 100 ms.
- Acceptance record: specs/NNN-hardening/acceptance.md table with AC-1…AC-36, steps, result, evidence; legacy-bugs.md for B1–B14.
- Docs: README.md at repo root (sections listed in the spec); update CLAUDE.md commands if anything changed; CHANGELOG.md with 1.0.0.
- Version: PROJECT_VER "1.0.0" in the root CMakeLists.txt; sdkconfig.defaults release profile (LV_USE_PERF_MONITOR=n, log level INFO).
- Optional D12 fade: lv_anim on image opacity 300 ms, only if it doesn't violate NFR-1 measurements.
```

## Done when
- `acceptance.md` shows all 36 ACs passing (or each failure with an agreed follow-up), README reviewed, tag `v1.0.0` on `main`.
