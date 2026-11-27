# Roadmap — Tea Timer LVGL app with Spec Kit

**Target:** Waveshare ESP32-S3-Touch-LCD-4.3 (N16R8, 800×480 RGB, GT911, CH422G) · ESP-IDF 5.4.x · LVGL 8.4.0 (registry, unmodified) · Turkish UI.
**Sources of truth:** `docs/product/functional-spec.md` (FR-x, NFR-x), `docs/design/technical-spec.md` (architecture, milestones M1–M8), `docs/design/ui-spec.md` (UI), `docs/hardware/hardware.md` (board), `docs/product/acceptance-criteria.md` (AC-x), `docs/product/decisions.md` (open questions Q1–Q15 and design decisions D0–D12).

The repo contains the documentation (`docs/`, `assets/`), Spec Kit 1.0.4 (`.specify/`, PowerShell scripts, sequential feature numbering, `.claude/skills/speckit-*`) and the slice 00 feature folder `specs/001-handover-reorg/`. No firmware code yet; the constitution is ratified in slice 00 (step 2).

---

## 1. Slices at a glance

| # | Slice (feature short name) | Milestone | Depends on | Flashable outcome | Key ACs |
|---|---|---|---|---|---|
| 00 | Docs reorganisation (`specs/001-handover-reorg`, done) + constitution | — | — | n/a (docs only) | — |
| 01 | `board-bringup` | M1 | 00 | Blank LVGL screen with a label, touch echo, no tearing, native USB enumerates | AC-30 (partly) |
| 02 | `brew-model` | M2 | 00 | Host test binary passes (no device needed) | AC-26 |
| 03 | `main-screen` | M3 | 01, 02 | Full main screen, Start/Reset, live state with hard-wired defaults | AC-1…8 |
| 04 | `settings-overlay` | M4a | 03 | Intervals editable on device, persisted in NVS, live re-evaluation | AC-9…12, AC-29 |
| 05 | `sound-alerts` | M4b | 04 | Buzzer patterns on transitions, "Çay hazır!" toast, mute toggle | AC-31…36 |
| 06 | `wifi-provisioning` | M5 | 04 | SoftAP + captive portal, STA connect, fallback AP, Wi-Fi icon | AC-13…19 |
| 07 | `time-sync` | M6 | 06 | SNTP clock in header, TZ, brew resume after power cut | AC-20…23 |
| 08 | `web-settings` | M7 | 06, 07 (05 for buzzer test) | Full REST API + settings page over LAN and AP | AC-10, 12, 21, 24, 25, 33, 35 |
| 09 | `hardening` | M8 | all | Zero warnings, full AC run, release README | AC-26…30, all |

```
00 ─┬─> 01 ─┐
    └─> 02 ─┴─> 03 ─> 04 ─┬─> 05 ───────────┐
                          └─> 06 ─> 07 ─> 08 ┴─> 09
```

- **01 and 02 can run in parallel** (02 is pure C and needs no hardware).
- **05 and 06 can run in parallel** after 04 if two people work on it; for one person, do 05 first (smaller, finishes the offline product).
- 08 reuses the settings API from 04, the network stack from 06 and the clock/TZ from 07. Slice 06 already ships a *minimal* provisioning page; 08 replaces it with the full page.

### Why these slice boundaries
- Each slice maps to one milestone of technical-spec §10 except **M4, which is split** into settings (04) and sound (05): they touch different hardware and have separate ACs, and keeping slices small keeps `tasks.md` reviewable.
- Every slice ends flashable and testable against named ACs, so each Spec Kit feature has an objective "done".
- The pure logic (02) is isolated first so the UI slices consume a tested API (fixes legacy bug B9).

---

## 2. Spec Kit workflow per slice

Run this loop once per slice, on its own feature branch (Spec Kit creates `NNN-<short-name>` and `specs/NNN-<short-name>/`).

| Step | Command | What to do |
|---|---|---|
| 1 | `/speckit-specify <prompt from the slice file>` | Review `spec.md`: user stories, FR/AC IDs traced to `docs/product/`, no stack details leaking in |
| 2 | `/speckit-clarify` | Optional. Use it when the spec shows `[NEEDS CLARIFICATION]`; answer from the defaults in `docs/product/decisions.md` |
| 3 | `/speckit-plan <prompt from the slice file>` | Review `plan.md`, `research.md`, `data-model.md`, `contracts/`, `quickstart.md`. Check the Constitution Check passes |
| 4 | `/speckit-checklist` | Optional. Useful for 06 (network edge cases) and 08 (API contract) |
| 5 | `/speckit-tasks` | Check tasks follow the slice's "Notes for tasks" and end with a device verification task |
| 6 | `/speckit-analyze` | Fix any spec ↔ plan ↔ tasks inconsistency before coding |
| 7 | `/speckit-implement` | Build after each phase (`idf.py build`), flash at the end |
| 8 | `/speckit-converge` | If anything in the spec was left unbuilt |
| 9 | Device check | Run the slice's **Done when** list and the ACs it covers, record results in `specs/NNN-*/quickstart.md` |
| 10 | Merge | Merge the feature branch into `main`, tag `m<N>` |

**Prompt discipline used in the slice files**
- `/speckit-specify` prompts say **what** and **why**, with requirement IDs (FR-x, AC-x) so the spec traces back to `docs/product/`. Hardware facts appear only where they are product constraints (e.g. "no RTC", "800×480 touch screen").
- `/speckit-plan` prompts carry the **how**: ESP-IDF components, file layout from `docs/design/technical-spec.md §3`, interfaces from §4, threading rules from §5, test approach from §9.
- Both point at the documents in `docs/` instead of copying them, so those documents stay the single source of truth.

---

## 3. Before you start

1. Finish **slice 00**: the docs reorganisation is done (`specs/001-handover-reorg`); ratify the constitution with `/speckit-constitution`.
2. Read [decisions.md](product/decisions.md) and confirm or change the defaults. D0–D12 affect slice 03 and must be settled before its `/speckit-specify`.
3. Get the hardware for slice 05: a 3.3 V passive buzzer module + HY2.0 3P cable (`docs/hardware/hardware.md §2a`). Slices 01–04 don't need it.
4. Install tools: ESP-IDF 5.4.x, Node.js (for `lv_font_conv` and the image converter in slice 03), a host C compiler + CMake (slice 02 tests).

---

## 4. Requirement coverage

| Requirement | Slice |
|---|---|
| FR-1, FR-2, FR-3 | 02 (logic), 03 (display) |
| FR-4, FR-5, FR-6, FR-7, FR-8 | 04 (device), 08 (web) |
| FR-9, FR-10, FR-11, FR-12, FR-13 | 02 (logic), 03 (UI) |
| FR-14 | 07 |
| FR-15, FR-16, FR-17, FR-18 | 07 (device), 08 (TZ on web) |
| FR-19 … FR-25 | 06 |
| FR-26, FR-27, FR-28 | 08 |
| FR-29 … FR-34 | 05 (FR-34 quiet hours needs the clock: logic in 05, active once 07 lands; editing in 08) |
| NFR-1 | every UI slice; verified in 09 |
| NFR-2, NFR-4 | 01 onward; verified in 09 |
| NFR-3 | 04, 07; verified in 09 (AC-29) |
| NFR-5 | 02 |
| Legacy bugs B1–B14 (`docs/legacy/legacy-analysis.md §5`) | B11–B14 in 01; B1, B8, B9 in 02; B3–B7, B10 in 03; B2 in 07; B5 audited again in 09 |

---

## 5. Risks and where they are handled

| Risk | Slice | Mitigation |
|---|---|---|
| Ported board code breaks when renamed / restructured | 01 | Port first with minimal edits, flash, then refactor CH422G to the shadow-byte API in a second commit |
| RGB panel drift when Wi-Fi is active (PSRAM contention) | 06 | Mitigation ladder in `docs/hardware/hardware.md §8`; AC-19 30-minute soak is part of 06's Done-when |
| Turkish glyphs missing / font memory | 03 | Generate fonts with exact ranges; AC-8 visual check with a test string containing every glyph |
| White image backgrounds on coloured circle (design) | 03 | See decisions D9: alpha-key the PNGs in a reproducible script |
| LVGL calls from non-LVGL tasks (crashes, glitches) | 04–08 | Constitution rule + event → queue/flags → 250 ms `lv_timer` pattern; reviewed in every `/speckit-analyze` |
| Captive portal behaviour differs on Android / iOS | 06 | Test both in Done-when; detection URLs from `technical-spec §4.4` |
| Flash wear from NVS writes | 04, 07 | Writes only on Start/Reset/Save (NFR-3), log every write, AC-29 |
| Unclear product decisions | all | Defaults in `docs/product/decisions.md`; specs record the default and move on |
