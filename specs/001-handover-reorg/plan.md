# Implementation Plan: Handover Pack Reorganisation (Slice 00)

**Branch**: `001-handover-reorg` | **Date**: 2026-11-27 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/001-handover-reorg/spec.md`

## Summary

Dissolve the one-off `handover/` pack (41 files) into the permanent repository layout: documents under `docs/{product,design,hardware,legacy}/`, source images under top-level `assets/`, and merged duplicates (entry page, decisions, UI). The approach is: (1) baseline commit of the untouched pack plus the existing `docs/` and `CLAUDE.md`, with a SHA-256 manifest; (2) `git mv` every relocated file so history follows the rename; (3) merge the three duplicated topics by hand, keeping every ID and section number; (4) rewrite all path links and number-style references ("03 §4.1") with a fixed rewrite table; (5) prove it with a read-only validation script (no `handover` references, links resolve, IDs counted, checksums match). Details: [research.md](research.md), [contracts/](contracts/).

## Technical Context

**Language/Version**: Markdown documents; PowerShell 5.1 (Windows) for the validation script, with an equivalent POSIX `sh`/Git Bash fallback — no new toolchain

**Primary Dependencies**: git (rename tracking, baseline commit); nothing else

**Storage**: Files in the repository; git history preserves the original pack (FR-002)

**Testing**: `specs/001-handover-reorg/validate.ps1` — read-only checks defined in [quickstart.md](quickstart.md); checksum manifest compare

**Target Platform**: The repository itself (developer machines on Windows/Linux; Claude Code agents)

**Project Type**: Documentation / repository restructuring (no firmware code touched)

**Performance Goals**: N/A

**Constraints**: Binary files byte-identical; requirement wording unchanged; IDs and section numbers stable; `.specify/`, `.claude/` untouched; nothing from `docs/legacy/` in a future build path (ESP-IDF only builds `main/` and `components/`)

**Scale/Scope**: 41 handover files → 37 moved (31 byte-identical) + 4 merged; ~15 existing docs files (+ `CLAUDE.md`) with ~70 `handover` path references; ~155 number-style references across documents

## Constitution Check

*GATE: Must pass before Phase 0 research. Re-check after Phase 1 design.*

`.specify/memory/constitution.md` is still the unfilled template (ratifying it is the follow-up step of slice 00). Gates are taken from the draft principles in `docs/slices/00-constitution.md` that apply to a documentation change:

| Draft principle | Gate for this feature | Pre-design | Post-design |
|---|---|---|---|
| I. Spec-traceable delivery | FR/NFR/AC/B/Q/D/M IDs keep their meaning and are defined exactly once; slice prompts keep tracing to them | PASS — spec FR-008, SC-004 | PASS — ID counting in validation; section numbers preserved by the merge design ([contracts/reference-rewrite-rules.md](contracts/reference-rewrite-rules.md)) |
| IV. Known-good board code changed only when necessary | Board bring-up code moves byte-identical, labelled "port source" | PASS | PASS — checksum check covers `.c/.h/.yml/.txt` too |
| IV. No demo/legacy code compiled | Legacy app and C arrays outside build paths, labelled | PASS | PASS — `docs/legacy/` is never an IDF component dir |
| VII. Simplicity — resolve with defaults, don't re-debate | Restructure only; no rewriting of requirements or decisions | PASS | PASS |
| Governance — CLAUDE.md holds runtime guidance | CLAUDE.md updated to new paths | PASS | PASS |

No violations → Complexity Tracking empty.

## Project Structure

### Documentation (this feature)

```text
specs/001-handover-reorg/
├── spec.md
├── plan.md                         # this file
├── research.md                     # Phase 0
├── data-model.md                   # Phase 1: entities, ID inventory
├── quickstart.md                   # Phase 1: validation guide
├── contracts/
│   ├── target-layout.md            # the required end-state tree + README duties
│   ├── file-mapping.md             # all 41 files: old → new / merged (FR-004)
│   └── reference-rewrite-rules.md  # path + "NN §x" rewrite table, merged-section numbering
├── checklists/requirements.md
├── manifest-before.sha256          # created during implement (baseline)
├── validate.ps1                    # created during implement
└── tasks.md                        # /speckit-tasks
```

### Repository layout after this feature

```text
tea-time/
├── CLAUDE.md                       # updated; template removed
├── .gitignore                      # new (FR-017)
├── assets/
│   ├── README.md
│   └── images/                     # 6 PNGs (source of truth)
├── docs/
│   ├── README.md                   # single entry (absorbs handover README + old docs README)
│   ├── roadmap.md
│   ├── slices/00…09-*.md
│   ├── product/
│   │   ├── functional-spec.md
│   │   ├── acceptance-criteria.md
│   │   └── decisions.md            # Q1–Q15 + D0–D12
│   ├── design/
│   │   ├── technical-spec.md
│   │   └── ui-spec.md              # 04-ui-spec + ui-design-reference
│   ├── hardware/
│   │   ├── hardware.md
│   │   └── datasheets/ (README + 6 PDFs)
│   └── legacy/
│       ├── README.md               # status of each legacy item (from reference/README)
│       ├── legacy-analysis.md
│       ├── app/                    # lv_tea_timer.c/.h — reference only
│       ├── lvgl8_c_arrays/         # 5 .c — reference only
│       └── board_bringup/          # 10 files — port source for slice 01
├── specs/
├── .specify/  .claude/             # untouched
```

**Structure Decision**: Topic folders under `docs/` (product = what, design = how, hardware = board, legacy = past) match how the slice prompts consume documents; `assets/` is top-level because slice 03's generator scripts read it as build input. Full contract: [contracts/target-layout.md](contracts/target-layout.md).

## Implementation phases (for /speckit-tasks)

1. **Preserve** — confirm with the user, rename `master`→`main`, add `.gitignore`, commit everything as-is (baseline), write `manifest-before.sha256` of all 41 files, create branch `001-handover-reorg`.
2. **Relocate** — `git mv` per [file-mapping.md](contracts/file-mapping.md) (37 files), renaming numbered docs.
3. **Merge** — build `docs/README.md`, `docs/product/decisions.md`, `docs/design/ui-spec.md`, `docs/legacy/README.md`, `CLAUDE.md`; delete the absorbed sources.
4. **Rewrite references** — apply [reference-rewrite-rules.md](contracts/reference-rewrite-rules.md) to every `.md` file and `CLAUDE.md`; fix the two dangling references; update slice 00 and roadmap slice-00 row (FR-014).
5. **Validate** — run `validate.ps1` ([quickstart.md](quickstart.md)); remove empty `handover/`; commit.

## Complexity Tracking

None.
