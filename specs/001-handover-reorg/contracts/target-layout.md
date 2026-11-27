# Contract: Target repository layout

The end state the validation checks against. Paths are relative to the repo root.

| Path | Content | Must contain / state |
|---|---|---|
| `CLAUDE.md` | agent guidance | Start at `docs/README.md`; hardware → `docs/hardware/hardware.md`; datasheets → `docs/hardware/datasheets/`; UI → `docs/design/ui-spec.md`; milestones → `docs/design/technical-spec.md §10`; roadmap → `docs/roadmap.md` |
| `.gitignore` | ignore rules | per research R7 |
| `assets/README.md` | image inventory, state→image map, conversion notes, licensing note (Q6) | legacy arrays referenced as `docs/legacy/lvgl8_c_arrays/` (reference only) |
| `assets/images/*.png` | 6 PNGs | byte-identical |
| `docs/README.md` | entry point | product summary + 4 capabilities, target summary table, reading order linking every doc below, how to run a slice |
| `docs/roadmap.md` | roadmap | slice 00 row = handover reorganisation + constitution |
| `docs/slices/00…09-*.md` | slice prompts | all quoted paths exist (future firmware paths excepted) |
| `docs/product/functional-spec.md` | FR-1…34, NFR-1…5 | wording unchanged |
| `docs/product/acceptance-criteria.md` | AC-1…36 | AC-19 → `hardware §8` |
| `docs/product/decisions.md` | §1 Q1–Q15, §2 D0–D12 | each ID once |
| `docs/design/technical-spec.md` | architecture, M1–M8 | repo-layout tree's `docs/handover/` line → `docs/` + `assets/` |
| `docs/design/ui-spec.md` | §1 layout (+canvas link), §2 states, §3 palette/per-state/type, §4 fonts, §5 overlay, §5a toast, §6 touch, §7 not-in-design | no reference to a missing section; complete without canvas |
| `docs/hardware/hardware.md` | board | datasheet links → `datasheets/` |
| `docs/hardware/datasheets/` | README + 6 PDFs | byte-identical PDFs |
| `docs/legacy/README.md` | status of each legacy item | `app/` and `lvgl8_c_arrays/`: **reference only — do not compile or port**; `board_bringup/`: **port source for slice 01** + porting notes |
| `docs/legacy/legacy-analysis.md` | B1–B14 | |
| `docs/legacy/app/` | `lv_tea_timer.c/.h` | byte-identical |
| `docs/legacy/lvgl8_c_arrays/` | 5 `.c` | byte-identical |
| `docs/legacy/board_bringup/` | 10 files | byte-identical |

**Must not exist**: `handover/`, `docs/decisions.md`, `docs/ui-design-reference.md`, `CLAUDE.md.template` anywhere.
**Must not change**: `.specify/` (except `feature.json`), `.claude/`.
