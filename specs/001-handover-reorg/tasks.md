---
description: "Task list for the handover pack reorganisation (Slice 00)"
---

# Tasks: Handover Pack Reorganisation (Slice 00)

**Input**: Design documents from `specs/001-handover-reorg/`

**Prerequisites**: [plan.md](plan.md), [spec.md](spec.md), [research.md](research.md), [data-model.md](data-model.md), [contracts/](contracts/), [quickstart.md](quickstart.md)

**Tests**: No unit tests (documentation feature). Verification is the read-only validator `specs/001-handover-reorg/validate.ps1` defined in [quickstart.md](quickstart.md), built in Phase 2 and run at the end of each story.

**Organization**: Tasks are grouped by user story (US1–US6 from spec.md). All paths are relative to the repo root `D:\work_iot\tea-time`.

**Ground rules for every task**
- Never edit files under `docs/legacy/` other than `docs/legacy/README.md` and `docs/legacy/legacy-analysis.md` (code must stay byte-identical).
- Never change requirement wording; only cross-reference targets (FR-008).
- Rewrites follow [contracts/reference-rewrite-rules.md](contracts/reference-rewrite-rules.md); destinations follow [contracts/file-mapping.md](contracts/file-mapping.md).
- Do not touch `.specify/` (except `feature.json`) or `.claude/`.

## Format: `[ID] [P?] [Story] Description`

- **[P]**: Can run in parallel (different files, no dependencies on incomplete tasks)
- **[Story]**: User story from spec.md (US1–US6)

---

## Phase 1: Setup (Preserve the original)

**Purpose**: FR-002, FR-017 — make the untouched pack recoverable before anything moves.

- [ ] T001 Ask the user to confirm: rename branch `master`→`main`, create the baseline commit of the current tree, then create branch `001-handover-reorg`. Stop if not confirmed.
- [ ] T002 Create `.gitignore` at repo root with: `build/`, `build-host/`, `sdkconfig`, `sdkconfig.old`, `managed_components/`, `__pycache__/`, `*.pyc`, `.vscode/`, `.idea/`, and a comment that `dependencies.lock` is intentionally tracked (B11) (research R7)
- [ ] T003 Write `specs/001-handover-reorg/manifest-before.sha256`: one line per file under `handover/` (all 41), format `<sha256>  <path relative to repo root>`, sorted by path (e.g. `Get-ChildItem handover -Recurse -File | Get-FileHash -Algorithm SHA256`)
- [ ] T004 Run `git branch -m master main`, `git add -A`, and commit "Baseline: handover pack, docs roadmap, Spec Kit setup" on `main` (with the attribution trailer from the session instructions)
- [ ] T005 Create and switch to branch `001-handover-reorg` (`git switch -c 001-handover-reorg`)

**Checkpoint**: `git log --oneline` shows the baseline commit; `git status` is clean.

---

## Phase 2: Foundational (Validator + relocations)

**Purpose**: The validator every story uses, and the 37 file moves every story builds on.

- [ ] T006 Create `specs/001-handover-reorg/validate.ps1` (PowerShell 5.1, read-only, exit code 1 on any FAIL) implementing the seven checks in [quickstart.md](quickstart.md) §1:
  - `NoHandoverDir`: `Test-Path handover` is false.
  - `NoHandoverText`: no case-insensitive `handover` match in any file outside `.git/` and `specs/001-handover-reorg/` (skip binary extensions `.png,.pdf`).
  - `Layout`: every path in [contracts/target-layout.md](contracts/target-layout.md) table exists (expand `*.png` = 6 files, datasheets = README + 6 PDFs, `app/` 2, `lvgl8_c_arrays/` 5, `board_bringup/` 10); "must not exist" paths absent (`handover/`, `docs/decisions.md`, `docs/ui-design-reference.md`, any `CLAUDE.md.template`).
  - `Checksums`: for the 31 byte-identical files (kinds image, datasheet, code in file-mapping.md), map old→new path with a hard-coded table taken from file-mapping.md and compare against `manifest-before.sha256`.
  - `Links`: in every `.md` under `docs/`, `assets/`, plus `CLAUDE.md`, resolve each relative Markdown link `](path)` (strip `#anchor`, skip `http(s):`, `mailto:`) against the file's folder; resolve each backticked path starting with `docs/`, `assets/` or `specs/` against the repo root (strip trailing ` §…`); skip backticked paths starting with `components/`, `main/`, `tools/`, `build`.
  - `ShortRefs`: find `(legacy-analysis|functional-spec|technical-spec|ui-spec|hardware|acceptance-criteria|decisions) §(\d+[a-z]?(\.\d+)?)`; check the target doc has a heading `#… <n>.` or `#… <n> ` / `§<n>` matching; FAIL on any remaining regex `\b0[1-7] ?§` in those files.
  - `Ids`: count definitions — FR `^\s*- \*\*FR-(\d+)` in `docs/product/functional-spec.md` (=34, unique), NFR (=5), AC `\*\*AC-(\d+)\*\*` in `docs/product/acceptance-criteria.md` (=36), B rows `^\| B(\d+) \|` in `docs/legacy/legacy-analysis.md` (=14), Q rows `^\| Q(\d+) \|` (=15) and D rows `^\| D(\d+) \|` (=13) in `docs/product/decisions.md`, M `\*\*M(\d) ` in `docs/design/technical-spec.md` (=8); each ID defined once.
  - Print `PASS`/`FAIL <detail>` per check.
- [ ] T007 Create target folders `docs/product`, `docs/design`, `docs/hardware/datasheets`, `docs/legacy/app`, `docs/legacy/lvgl8_c_arrays`, `docs/legacy/board_bringup`, `assets/images`
- [ ] T008 [P] `git mv` the six numbered documents and `assets/README.md` per [file-mapping.md](contracts/file-mapping.md) rows 2–7 and 10: `handover/01-legacy-analysis.md`→`docs/legacy/legacy-analysis.md`, `handover/02-functional-spec.md`→`docs/product/functional-spec.md`, `handover/03-technical-spec.md`→`docs/design/technical-spec.md`, `handover/04-ui-spec.md`→`docs/design/ui-spec.md`, `handover/05-hardware.md`→`docs/hardware/hardware.md`, `handover/06-acceptance-criteria.md`→`docs/product/acceptance-criteria.md`, `handover/assets/README.md`→`assets/README.md`
- [ ] T009 [P] `git mv` the 6 PNGs `handover/assets/images/*.png` → `assets/images/` (rows 11–16)
- [ ] T010 [P] `git mv` the 5 files `handover/assets/lvgl8_c_arrays/*.c` → `docs/legacy/lvgl8_c_arrays/` (rows 17–21)
- [ ] T011 [P] `git mv` `handover/datasheets/README.md` and the 6 PDFs → `docs/hardware/datasheets/` (rows 22–28)
- [ ] T012 [P] `git mv` the 10 files in `handover/reference/board_bringup/` → `docs/legacy/board_bringup/` and the 2 files in `handover/reference/legacy_app/` → `docs/legacy/app/` (rows 30–41)
- [ ] T013 Commit "Move handover files to permanent locations" (moves only, no content edits, so git records pure renames)

**Checkpoint**: `handover/` holds only the 4 merge sources (`README.md`, `07-open-questions.md`, `CLAUDE.md.template`, `reference/README.md`). `validate.ps1` runs; `Checksums` passes; other checks may still fail.

---

## Phase 3: User Story 1 — One documentation home (Priority: P1) 🎯 MVP

**Goal**: `docs/README.md` is the single entry page; the handover README is absorbed.

**Independent Test**: Open `docs/README.md`: product summary, target summary table, reading order linking every document in [contracts/target-layout.md](contracts/target-layout.md), slice usage; `handover/README.md` no longer exists.

- [ ] T014 [US1] Rewrite `docs/README.md` with sections (rewrite-rules §3): **What this is** (from `handover/README.md` intro + the 4 new capabilities; legacy location reworded to "in the legacy repository", research R6), **Target summary** (the handover table verbatim), **Reading order** (1 `product/functional-spec.md`, 2 `product/acceptance-criteria.md`, 3 `product/decisions.md`, 4 `design/technical-spec.md`, 5 `design/ui-spec.md`, 6 `hardware/hardware.md`, 7 `legacy/legacy-analysis.md`, 8 `roadmap.md`, 9 `slices/`), **Working with slices** (keep the current docs README "How to use a slice file" content), **Folder map** (`assets/`, `docs/product|design|hardware|legacy`, `specs/`), and a pointer that board bring-up code for slice 01 is in `legacy/board_bringup/`
- [ ] T015 [US1] Replace the handover README's "How to start the new repo" steps in `docs/README.md` with: "Start at `roadmap.md` → slice 00 (done: this layout) → `/speckit-constitution` → slice 01"
- [ ] T016 [US1] `git rm handover/README.md`

**Checkpoint**: entry page complete (its links are fully validated after US4/US5 create `decisions.md` and finish `ui-spec.md`).

---

## Phase 4: User Story 2 — Nothing lost, every reference resolves (Priority: P1)

**Goal**: All references inside the moved documents point to new names and existing sections; dangling refs fixed.

**Independent Test**: `validate.ps1` checks `Checksums`, `ShortRefs` pass for the five moved docs; no `0N §` forms remain.

- [ ] T017 [P] [US2] In `docs/product/functional-spec.md`, apply rewrite-rules §2: e.g. `(see 02 §3)`→`(see functional-spec §3)`, `03 §7`→`technical-spec §7`, `03 §8`→`technical-spec §8`, `04`→`ui-spec`, `05 §2a`→`hardware §2a`, `Q2/Q3/Q4/Q5/Q14` unchanged; relative links, if any, to new relative paths
- [ ] T018 [P] [US2] In `docs/product/acceptance-criteria.md`, rewrite `02 §2`→`functional-spec §2`, `03 §4.5`→`technical-spec §4.5`, `04 §4`→`ui-spec §4`, and fix AC-19 `(05 §5)`→`(hardware §8)` (research R6)
- [ ] T019 [P] [US2] In `docs/design/technical-spec.md`, rewrite all `02 §…`, `04 §…`, `05 §…`, `07 Q12` forms; in the §3 repository tree replace `└── docs/handover/  # this pack` with `├── assets/images/  # source PNGs` and `└── docs/  # product, design, hardware, legacy docs`, and `generated from docs/handover/assets/images` → `generated from assets/images`; `reference/board_bringup` → `docs/legacy/board_bringup`; `assets/README.md` stays; `assets/lvgl8_c_arrays/` → `docs/legacy/lvgl8_c_arrays/`
- [ ] T020 [P] [US2] In `docs/hardware/hardware.md`, rewrite `02 §…`, `03 §…`, `07 Q…` forms, `reference/board_bringup/` → `../legacy/board_bringup/` (link) or `docs/legacy/board_bringup/` (backticks), keep `datasheets/` links (now relative to `docs/hardware/`)
- [ ] T021 [P] [US2] In `docs/legacy/legacy-analysis.md`, rewrite `reference/legacy_app/` → `docs/legacy/app/`, `reference/board_bringup/` → `docs/legacy/board_bringup/`, `assets/images/` stays, `02 §…`/`03 §…`/`04 §…`/`05 §…` short forms; keep the legacy-repo paths (`main/main.c`, `components/lvgl__lvgl/…`) unchanged but make clear they refer to the legacy repository
- [ ] T022 [P] [US2] In `assets/README.md`, rewrite `lvgl8_c_arrays/` → `docs/legacy/lvgl8_c_arrays/` (reference only), `04 §3 card` → `ui-spec §3`, `07 Q6` → `decisions Q6`; keep the licensing section (FR-016)
- [ ] T023 [P] [US2] In `docs/hardware/datasheets/README.md`, update `[../05-hardware.md](../05-hardware.md)` → `[../hardware.md](../hardware.md)`
- [ ] T024 [US2] Run `validate.ps1`; fix every `ShortRefs`/`Links` failure in the files of T017–T023 (failures in docs not yet merged are expected)

**Checkpoint**: moved documents are internally consistent.

---

## Phase 5: User Story 3 — Stable identifiers (Priority: P1)

**Goal**: Every ID family keeps its IDs and wording (FR-008, SC-004).

**Independent Test**: `validate.ps1` `Ids` passes; wording diff shows only reference changes.

- [ ] T025 [US3] Run `git diff main -M -- docs/product/functional-spec.md docs/product/acceptance-criteria.md docs/legacy/legacy-analysis.md docs/design/technical-spec.md` and confirm every changed line differs only in a cross-reference target; revert any other wording change
- [ ] T026 [US3] After US4 (decisions merge) is done, run `validate.ps1` and confirm `Ids` PASS (FR 34, NFR 5, AC 36, B 14, Q 15, D 13, M 8, each once); if the regexes miss a legitimate format, fix the regex in `specs/001-handover-reorg/validate.ps1`, not the documents

---

## Phase 6: User Story 4 — De-duplicated documents (Priority: P2)

**Goal**: One home each for decisions and UI (SC-006, FR-010, FR-011).

**Independent Test**: `docs/product/decisions.md` has §1 Q1–Q15 and §2 D0–D12; `docs/design/ui-spec.md` has §1–§7 with palette in §3; `docs/decisions.md`, `docs/ui-design-reference.md`, `handover/07-open-questions.md` are gone.

- [ ] T027 [P] [US4] Create `docs/product/decisions.md`: title "Decisions", short intro (open questions from the handover with their defaults; design-vs-spec decisions from the design review); `## 1. Open questions` = the full `handover/07-open-questions.md` intro sentence + table verbatim (keep its row order) with short refs rewritten (`02 §7a`→`functional-spec §7a`, `03 §2`→`technical-spec §2`, `05 §…`→`hardware §…`, `FR-19` unchanged); `## 2. Design decisions` = the content of `docs/decisions.md` (intro + D0–D12 table + "When a decision changes" line), rewriting: canvas paragraph keeps the link; "refers to a palette in §3 that is not in the file; the design is the only palette source" → "had no palette section; it is now `ui-spec §3`"; `handover/07-open-questions.md` → `§1 above`; `ui-design-reference.md §3` → `ui-spec §3.2`; `04 §2/§4/§5a/§6` → `ui-spec §…`; FR-11/AC-x unchanged
- [ ] T028 [US4] `git rm handover/07-open-questions.md docs/decisions.md`
- [ ] T029 [P] [US4] Merge into `docs/design/ui-spec.md` per rewrite-rules §3: keep title and intro; `## 1. Layout` = existing canvas link text reworded to "Visual source: <link> (Design A · Porselen). The written values below are authoritative for implementation." + `docs/ui-design-reference.md` §1 content (ASCII layout, header, main area, footer timeline) with its `[D#]` markers kept and `decisions.md` links → `../product/decisions.md`; `## 2. UI states` unchanged; new `## 3. Palette, per-state values and type scale` with `### 3.1 Per-state values` (design-ref §2), `### 3.2 Neutral palette and spec token mapping` (design-ref §3), `### 3.3 Type scale` (design-ref §4); `## 4`, `## 5`, `## 5a`, `## 6` unchanged except short refs (`02 §…`→`functional-spec §…`, FR-x unchanged); new `## 7. Elements not in the design` (design-ref §5). Replace in-doc references `§3` palette tokens (`text_primary`, `ok`, `warn`, `danger`, `card`, `muted`) so they point to §3.2
- [ ] T030 [US4] `git rm docs/ui-design-reference.md`
- [ ] T031 [US4] Run `validate.ps1`; confirm `ShortRefs` resolves every `ui-spec §3…` and `decisions` reference in `docs/design/` and `docs/product/`

---

## Phase 7: User Story 5 — Resources placed for later slices (Priority: P2)

**Goal**: Each resource folder states what it holds, who uses it, and its status (FR-015, FR-016).

**Independent Test**: `docs/legacy/README.md`, `assets/README.md`, `docs/hardware/datasheets/README.md` exist with status labels; `handover/reference/` is gone.

- [ ] T032 [US5] Create `docs/legacy/README.md` from `handover/reference/README.md`: intro "Material from the legacy firmware. Nothing here is compiled; ESP-IDF builds only `main/` and `components/`."; table of items with status: `legacy-analysis.md` (what the old app did, bugs B1–B14), `app/` (**reference only — do not compile or port**; tea-specific line ranges kept), `lvgl8_c_arrays/` (**reference only — do not compile**; posterised `cay_acik`; slice 03 regenerates from `assets/images/`), `board_bringup/` (**port source for slice 01**; file table and porting notes kept verbatim with paths updated: `components/board/` stays as the target)
- [ ] T033 [US5] `git rm handover/reference/README.md`
- [ ] T034 [P] [US5] Verify `assets/README.md` (after T022) has: inventory, state→image map, recommendation that names `assets/images/` as source of truth, licensing note with `decisions Q6`; add a one-line header "Used by slice 03 (image generation)" if missing
- [ ] T035 [P] [US5] Verify `docs/hardware/hardware.md` §9 datasheet table links resolve to `docs/hardware/datasheets/*.pdf` and `docs/hardware/datasheets/README.md` "Interpretation" link resolves

---

## Phase 8: User Story 6 — Roadmap, slices and agent guidance updated (Priority: P2)

**Goal**: `CLAUDE.md`, roadmap and all slice prompts use the new paths; slice 00 describes this work (FR-012…FR-014).

**Independent Test**: every path in every prompt in `docs/slices/` exists (validator `Links`); `CLAUDE.md.template` gone.

- [ ] T036 [US6] Update `CLAUDE.md` (already created from the template): replace "The full specs are in `handover/`. Read `handover/README.md` first." with "Start at `docs/README.md`. Requirement IDs (FR-x, AC-x) come from `docs/product/`. Roadmap and Spec Kit slice prompts: `docs/roadmap.md`."; `handover/05-hardware.md` → `docs/hardware/hardware.md`; `handover/datasheets/` → `docs/hardware/datasheets/`; `handover/03-technical-spec.md §10` → `docs/design/technical-spec.md §10`; add "UI layout, palette and fonts: `docs/design/ui-spec.md`"; board code line: "ported from `docs/legacy/board_bringup/`"; compare against `handover/CLAUDE.md.template` so no rule is dropped
- [ ] T037 [US6] `git rm handover/CLAUDE.md.template`
- [ ] T038 [P] [US6] Update `docs/roadmap.md`: "Sources of truth" line → `docs/product/functional-spec.md`, `docs/design/technical-spec.md`, `docs/design/ui-spec.md`, `docs/hardware/hardware.md`, `docs/product/acceptance-criteria.md`, `docs/product/decisions.md`; replace the "repo today contains only `handover/`…" paragraph with the current state; slice 00 table row → "Handover reorganisation + constitution" (FR-014); §3 step 2 → `docs/product/decisions.md`; §3 step 3 → `hardware §2a`; §4 legacy-bugs row → `docs/legacy/legacy-analysis.md §5`; §5 risk rows `05-hardware.md §8` → `hardware §8`, `03 §4.4` → `technical-spec §4.4`, `decisions.md` → `docs/product/decisions.md`
- [ ] T039 [P] [US6] Update `docs/slices/00-constitution.md`: Step 1 becomes "Done by `specs/001-handover-reorg`: handover dissolved into `docs/` + `assets/`, `CLAUDE.md`, `.gitignore`, baseline commit"; in the constitution prompt replace sources with `docs/README.md`, `docs/design/technical-spec.md`, `CLAUDE.md`, `docs/roadmap.md`, and every `handover/…` path per rewrite-rules §1 (`handover/02-functional-spec.md`→`docs/product/functional-spec.md`, `handover/06-…`→`docs/product/acceptance-criteria.md`, `handover/reference/board_bringup`→`docs/legacy/board_bringup`, `handover/07-open-questions.md and docs/decisions.md`→`docs/product/decisions.md`)
- [ ] T040 [P] [US6] Update `docs/slices/01-board-bringup.md`: `handover/05-hardware.md`→`docs/hardware/hardware.md`, `handover/reference/board_bringup/`→`docs/legacy/board_bringup/`, `handover/01-legacy-analysis.md §5`→`docs/legacy/legacy-analysis.md §5`, `handover/06-…`→`docs/product/acceptance-criteria.md`, `handover/03-technical-spec.md §N`→`docs/design/technical-spec.md §N`, `handover/05-hardware.md §N`→`docs/hardware/hardware.md §N`
- [ ] T041 [P] [US6] Update `docs/slices/02-brew-model.md` paths per rewrite-rules §1 (`handover/02-…`, `handover/04-ui-spec.md §2`, `handover/06-…`, `handover/03-… §4.1/§9`)
- [ ] T042 [P] [US6] Update `docs/slices/03-main-screen.md`: header link `[decisions.md](../decisions.md)` → `[decisions.md](../product/decisions.md)`; `docs/ui-design-reference.md` → `docs/design/ui-spec.md` with section map (`§1`→`ui-spec §1`, `§2–3`→`ui-spec §3.1–3.2`, `§5`→`ui-spec §7`); `docs/decisions.md` → `docs/product/decisions.md`; `handover/assets/images/` → `assets/images/`; `handover/assets/README.md` → `assets/README.md`; `handover/assets/lvgl8_c_arrays/` → `docs/legacy/lvgl8_c_arrays/`; other `handover/0N-…` per §1
- [ ] T043 [P] [US6] Update `docs/slices/04-settings-overlay.md` and `docs/slices/05-sound-alerts.md` paths per rewrite-rules §1/§3 (`docs/ui-design-reference.md §5` → `docs/design/ui-spec.md §7`, `handover/07-open-questions.md Q7` → `docs/product/decisions.md Q7`, `handover/05-hardware.md §2a` → `docs/hardware/hardware.md §2a`)
- [ ] T044 [P] [US6] Update `docs/slices/06-wifi-provisioning.md` and `docs/slices/07-time-sync.md` paths per rewrite-rules §1 (`handover/04-ui-spec.md §2`, `handover/03-… §4.2/§4.4/§5`, `handover/05-hardware.md §8`)
- [ ] T045 [P] [US6] Update `docs/slices/08-web-settings.md` and `docs/slices/09-hardening.md` paths per rewrite-rules §1 (`handover/03-… §4.5`, `handover/07-open-questions.md Q1/Q5`, `handover/06-…`, `handover/01-legacy-analysis.md §5`)
- [ ] T046 [US6] Run `validate.ps1`; fix all remaining `Links`/`NoHandoverText` failures in `CLAUDE.md`, `docs/roadmap.md`, `docs/README.md`, `docs/slices/*`

---

## Phase 9: Polish & Cross-Cutting

- [ ] T047 Remove the now-empty `handover/` folder (`Remove-Item handover -Recurse` only after confirming `Get-ChildItem handover -Recurse -File` returns nothing)
- [ ] T048 Run `powershell -ExecutionPolicy Bypass -File specs/001-handover-reorg/validate.ps1`; all seven checks PASS, exit code 0
- [ ] T049 Perform the six manual checks in [quickstart.md](quickstart.md) §2 and record results at the end of `specs/001-handover-reorg/quickstart.md` under "## Results (date)"
- [ ] T050 Commit "Dissolve handover pack into docs/ and assets/" on `001-handover-reorg`; ask the user before merging into `main`

---

## Dependencies & Execution Order

- **Phase 1 → Phase 2** strictly sequential (baseline before any move; moves committed before edits).
- **US1, US2, US4, US5** can start after Phase 2 and touch different files (US1: `docs/README.md`; US2: the five moved docs + `assets/README.md` + datasheets README; US4: `decisions.md`, `ui-spec.md`; US5: `docs/legacy/README.md`). Exception: T029 (ui-spec merge) and T019/US2 never touch the same file, but T022 (US2) must precede T034 (US5).
- **US3** T025 after US2; T026 after US4.
- **US6** after US4 (needs final `ui-spec` section numbers for slice 03 rewrites).
- **Phase 9** after all stories; T047 needs T016, T028, T033, T037 done (the 4 merge sources removed).

```
Setup → Foundational ─┬─ US1 ───────────────┐
                      ├─ US2 ── US3(T025) ──┤
                      ├─ US4 ── US3(T026) ──┼─ Polish
                      │     └─ US6 ─────────┤
                      └─ US5 ───────────────┘
```

## Parallel Execution Examples

- **Phase 2**: T008–T012 (independent `git mv` groups).
- **US2**: T017–T023 (one file each).
- **US4**: T027 and T029 (different files).
- **US6**: T038–T045 (one or two files each).
- **Across stories**: after Phase 2, one agent on US2, another on US4 + US5, a third on US1.

## Implementation Strategy

- **MVP** = Phase 1 + Phase 2 + US1: original preserved, every file in its new home, one entry page. Still has stale references, so don't stop there for long.
- **Complete increment** = + US2, US4, US5 (all content consistent), then US6 (prompts usable), US3 + Polish (proof).
- Commit after Phase 2 (pure renames), after US4 (merges), and at the end; this keeps rename detection clean in history.
