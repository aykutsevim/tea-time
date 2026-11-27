# Slice 00 — Docs reorganisation and constitution

**Goal:** a committed baseline repo with one documentation layout, `CLAUDE.md`, and a filled-in Spec Kit constitution, so every later `/speckit-plan` runs its Constitution Check against the project's real rules.
**Depends on:** nothing. **Produces:** `docs/` + `assets/` layout, `CLAUDE.md`, `.gitignore`, baseline commit on `main`, `.specify/memory/constitution.md`.

## Step 1 — docs reorganisation (done)

Done by the Spec Kit feature `specs/001-handover-reorg/` (spec, plan, tasks, file mapping, validator):

- The original delivery pack was committed as the baseline on `main`, then dissolved into `docs/product/`, `docs/design/`, `docs/hardware/`, `docs/legacy/` and `assets/` (full old → new table: `specs/001-handover-reorg/contracts/file-mapping.md`).
- Duplicates merged: one entry page (`docs/README.md`), one decisions log (`docs/product/decisions.md`), one UI spec (`docs/design/ui-spec.md`).
- `CLAUDE.md` and `.gitignore` created (`dependencies.lock` stays tracked, B11).
- Re-check any time: `powershell -ExecutionPolicy Bypass -File specs/001-handover-reorg/validate.ps1`.

## Step 2 — `/speckit-constitution` prompt

```text
Create the constitution for "Tea Timer", an ESP32-S3 + LVGL single-screen firmware for the Waveshare ESP32-S3-Touch-LCD-4.3. Sources: docs/README.md, docs/design/technical-spec.md, CLAUDE.md, docs/roadmap.md. Use these principles (each with a short rationale and how it is checked):

I. Spec-traceable delivery — every feature traces to requirement IDs in docs/product/functional-spec.md (FR-x, NFR-x) and docs/product/acceptance-criteria.md (AC-x). Specs, plans and tasks cite them. Work proceeds one slice at a time (docs/roadmap.md); each slice ends in a buildable, flashable state that is checked on the real device.

II. Pure, tested core logic (NON-NEGOTIABLE) — brew state logic lives in components/brew_model as pure C11 with no LVGL, FreeRTOS or ESP-IDF includes, and is covered by host unit tests at every threshold boundary (−1 s, 0, +1 s), validation and formatting. Logic changes land with tests first.

III. UI thread safety — every lv_* call outside the LVGL task holds lvgl_port_lock()/lvgl_port_unlock(). Network, settings, timer and buzzer code never call LVGL; they post events/flags that a UI lv_timer (250 ms) drains. Widgets update only when their value changes. The UI and brew timer must never block on Wi-Fi, SNTP, HTTP or NVS (FR-25, NFR-1).

IV. Unmodified dependencies and known-good board code — LVGL 8.4.x and esp_lcd_touch_gt911 come from the ESP Component Registry, unmodified, with a committed dependencies.lock and no absolute paths. No LVGL demo code is compiled. The board layer in components/board is ported from docs/legacy/board_bringup/ and changed only when necessary; the CH422G is driven through a shadow-byte API, never magic bytes.

V. Resource discipline — NVS writes only on user actions (Start, Reset, Save, Wi-Fi provisioning), never periodically (NFR-3); every NVS write is logged. Large buffers in PSRAM; images and fonts in flash rodata. Boot to first frame under 2 s (NFR-2).

VI. Code quality gates — C11, -Wall -Wextra -Werror on app components, no -Wno-format, PRIu32/PRId64 format macros, one static TAG per .c file, widget handles file-static, all user-visible Turkish strings in components/ui/ui_strings.c, fonts generated with Turkish glyphs and the exact generator command recorded in-repo.

VII. Simplicity — LAN-only device, no cloud, no auth in v1, no features beyond the specs in docs/product/; open questions are resolved with the defaults in docs/product/decisions.md and recorded, not re-debated.

Additional sections:
- "Technology constraints": ESP-IDF 5.4.x, target esp32s3, LVGL 8.4.0, 16 MB flash / 8 MB octal PSRAM (N16R8), custom partitions.csv (OTA-ready), LVGL task on core 1 and Wi-Fi on core 0, Turkish UI.
- "Development workflow": Spec Kit loop per slice (specify → clarify → plan → tasks → analyze → implement → device check), feature branch per slice merged to main, `idf.py build` must pass with zero warnings before merge, host tests must pass, the slice's ACs are checked on the device and recorded in the slice's quickstart.md.
- "Governance": the constitution overrides other practice docs; amendments need a version bump with a short rationale; CLAUDE.md holds day-to-day runtime guidance.

Version 1.0.0, ratified today.
```

## Done when
- `validate.ps1` passes; constitution has no `[PLACEHOLDER]` tokens and is version 1.0.0; `git log` on `main` shows the baseline and the reorganisation.
