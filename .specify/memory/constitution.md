<!--
Sync Impact Report
- Version change: 1.0.0 → 1.0.1 (PATCH: clarification, no rule added or removed)
- Modified principles:
  - VI. Code Quality Gates: the log-tag rule now reads "Each `.c` file that logs MUST define its
    own `static const char *TAG`". Reason: pure logic files (principle II) and host test files do
    not log; an unused TAG fails the build under -Werror, so the literal 1.0.0 wording contradicted
    VI's own zero-warning gate. Intent unchanged (one tag per logging file, legacy bug B12).
- Added sections: none
- Removed sections: none
- Templates: plan-template.md, spec-template.md, tasks-template.md — no constitution-specific
  wording affected, no edit needed.
- Follow-up outside this file: CLAUDE.md "Conventions" repeats the rule ("One `static const char
  *TAG` per `.c` file") — align it to the 1.0.1 wording.
- Deferred TODOs: none

Previous report (1.0.0, 2026-11-27): initial ratification from the template; principles I–VII,
sections Technology Constraints and Development Workflow added.
-->

# Tea Timer Constitution

Firmware for a single-screen, Turkish-language tea brew timer on the Waveshare
ESP32-S3-Touch-LCD-4.3. Product, design and hardware sources: `docs/README.md`.

## Core Principles

### I. Spec-Traceable Delivery

- Every feature MUST trace to requirement IDs in `docs/product/functional-spec.md` (FR-x, NFR-x)
  and `docs/product/acceptance-criteria.md` (AC-x); decisions cite Q-x / D-x from
  `docs/product/decisions.md`. Specs, plans and tasks MUST cite these IDs.
- Work MUST proceed one slice at a time in the order of `docs/roadmap.md`. Each firmware slice
  MUST end in a buildable, flashable state that is checked on the real device.
- IDs MUST NOT be renumbered or redefined; a changed requirement keeps its ID and is amended in place.

**Rationale**: traceability is what lets each slice prove "done" against the acceptance criteria.
**Check**: `/speckit-analyze` finds no requirement without tasks; each slice's `quickstart.md`
records its ACs as passed on the device.

### II. Pure, Tested Core Logic (NON-NEGOTIABLE)

- Brew state logic MUST live in `components/brew_model` as pure C11 with no LVGL, FreeRTOS or
  ESP-IDF includes.
- It MUST be covered by host unit tests at every threshold boundary (−1 s, 0, +1 s), threshold
  validation and elapsed-time formatting.
- Changes to this logic MUST land with their tests written first (red → green).

**Rationale**: the legacy app mixed logic into UI callbacks and could not be tested (legacy bug B9);
every visible behaviour depends on these rules being exact.
**Check**: host test run passes in every slice that touches the model (AC-26); grep shows no
forbidden includes in `components/brew_model`.

### III. UI Thread Safety

- Every `lv_*` call outside the LVGL task MUST hold `lvgl_port_lock()` / `lvgl_port_unlock()`.
- Network, settings, timer and buzzer code MUST NOT call LVGL; they post events or set flags that a
  UI `lv_timer` (250 ms) drains.
- Widgets MUST be updated only when their displayed value changes.
- The UI and brew timer MUST NOT block on Wi-Fi, SNTP, HTTP or NVS (FR-25, NFR-1).

**Rationale**: LVGL is not thread-safe; a single blocking call freezes the screen people rely on.
**Check**: code review and `/speckit-analyze` flag `lv_` calls outside `components/ui` and the LVGL
task; AC-18 and AC-36 measure no stall longer than 100 ms.

### IV. Unmodified Dependencies and Known-Good Board Code

- LVGL 8.4.x and `esp_lcd_touch_gt911` MUST come from the ESP Component Registry, unmodified, with a
  committed `dependencies.lock` containing no absolute paths. No LVGL demo code may be compiled.
- The board layer in `components/board` MUST be ported from `docs/legacy/board_bringup/` and changed
  only when necessary. The CH422G MUST be driven through a shadow-byte API, never magic bytes.
- Nothing else under `docs/legacy/` may be compiled or ported.

**Rationale**: the legacy repo modified LVGL in place and was not portable (B11, B14); the bring-up
code is proven on this exact hardware.
**Check**: AC-30; the lock file is reviewed on every dependency change.

### V. Resource Discipline

- NVS writes MUST happen only on user actions (Start, Reset, Save, Wi-Fi provisioning), never
  periodically (NFR-3), and every NVS write MUST be logged.
- Large buffers MUST live in PSRAM; images and fonts in flash rodata.
- Boot to first frame MUST stay under 2 s (NFR-2).

**Rationale**: flash wear, RGB panel stability under PSRAM load, and a device that is usable at once.
**Check**: AC-28 and AC-29 (log shows no writes while idle or brewing).

### VI. Code Quality Gates

- App components MUST compile as C11 with `-Wall -Wextra -Werror`; `-Wno-format` MUST NOT be used;
  format specifiers MUST use `PRIu32` / `PRId64`.
- Each `.c` file that logs MUST define its own `static const char *TAG` (never in a header);
  files that do not log (pure logic, host tests) define none. Widget handles MUST be file-static.
- All user-visible Turkish strings MUST live in `components/ui/ui_strings.c`.
- Fonts MUST be generated with Turkish glyphs, and the exact generator commands MUST be recorded
  in the repository.

**Rationale**: these rules fix legacy bugs B5, B6, B7 and B12 permanently.
**Check**: `idf.py build` with zero warnings before every merge (AC-27); AC-8 glyph check.

### VII. Simplicity

- The device is LAN-only: no cloud, no authentication in v1, no features beyond the specs in
  `docs/product/`.
- Open questions MUST be resolved with the defaults in `docs/product/decisions.md` and recorded
  there, not re-debated in specs or code.

**Rationale**: keeps every slice small and finishable; decisions stay in one place.
**Check**: `/speckit-analyze` and review reject scope not traceable to an FR.

## Technology Constraints

- ESP-IDF 5.4.x, target `esp32s3`; LVGL 8.4.0 (v9 only through a constitution amendment).
- Waveshare ESP32-S3-Touch-LCD-4.3, module N16R8: 16 MB flash, 8 MB octal PSRAM; custom
  `partitions.csv`, OTA-ready layout (`docs/design/technical-spec.md §8`).
- LVGL task on core 1, Wi-Fi on core 0.
- No RTC on the board: wall-clock time comes only from SNTP.
- UI language Turkish; display fixed at 800×480 landscape.

## Development Workflow

- Each slice runs the Spec Kit loop: specify → clarify (as needed) → plan → tasks → analyze →
  implement → device check, on its own feature branch merged into `main`.
- Before merge: `idf.py build` passes with zero warnings in app components, host tests pass, and
  the slice's ACs are checked on the device and recorded in the slice's `quickstart.md`.
- Documentation-only changes are checked with `specs/001-handover-reorg/validate.ps1` (links,
  references, IDs) before merge.
- Commits and merges into `main` happen only with the maintainer's approval.

## Governance

- This constitution overrides other practice documents. `CLAUDE.md` holds day-to-day runtime
  guidance and MUST NOT contradict it.
- Amendments are made with `/speckit-constitution`, include a short rationale in the Sync Impact
  Report, and bump the version:
  - MAJOR: a principle removed or redefined in a backward-incompatible way;
  - MINOR: a principle or section added, or guidance materially expanded;
  - PATCH: clarifications and wording.
- Every `/speckit-plan` MUST pass its Constitution Check; any justified violation MUST be recorded
  in the plan's Complexity Tracking table. `/speckit-analyze` treats constitution conflicts as
  critical.

**Version**: 1.0.1 | **Ratified**: 2026-11-27 | **Last Amended**: 2026-11-27
