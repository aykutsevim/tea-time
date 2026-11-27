# Research: Handover Pack Reorganisation

No `NEEDS CLARIFICATION` items were left in the Technical Context. The decisions below settle the open "how" questions.

## R1 — Preserving the original pack

- **Decision**: Commit the repository as it stands (handover, docs, CLAUDE.md, Spec Kit files, new `.gitignore`) on `main` as the baseline, record a SHA-256 manifest of the 41 files, then do all moves on branch `001-handover-reorg`.
- **Rationale**: The repo has no commits; the files are untracked, so a delete would be unrecoverable. A baseline commit satisfies FR-002 and lets `git log --follow` trace every moved file. The manifest proves byte-identity (SC-002).
- **Alternatives**: Zip archive of `handover/` in the repo (duplicates 10+ MB of PDFs, defeats "no handover folder"); external backup (not reproducible for others).
- **Note**: Rename `master`→`main` first (repo config says main branch is `main`). Both the rename and the commit need user confirmation at implement time.

## R2 — Moving files

- **Decision**: `git mv` for every relocated file; never copy-then-delete.
- **Rationale**: Keeps rename detection (100 % similarity for binaries and untouched code), keeps blame/history for docs that get only reference edits.
- **Alternatives**: Plain filesystem move + `git add -A` (works, but rename detection degrades for docs edited heavily in the same commit). Mitigation: do moves in one commit and edits in a later commit.

## R3 — Merging duplicates while keeping section numbers stable

- **Decision**:
  - `ui-spec.md` keeps the handover section numbers §1, §2, §4, §5, §5a, §6 and **inserts the design reference as §3** ("Palette, per-state values and type scale") — the exact gap the handover already referenced as "04 §3". The design-reference layout goes into §1 (with the canvas link kept); "elements not in the design" becomes §7.
  - `decisions.md`: §1 Open questions (Q1–Q15 table, verbatim, in the original row order), §2 Design decisions (D0–D12 table, verbatim), short intro explaining both.
  - `docs/README.md`: handover README content (product summary, the four new capabilities, target summary table) + reading order + roadmap/slice usage from the old docs README. The handover's "How to start the new repo" steps are replaced by "start from docs/roadmap.md, slice 00".
  - `docs/legacy/README.md`: from `handover/reference/README.md`, plus entries for `lvgl8_c_arrays/` and `legacy-analysis.md`, each with a status: *reference only* / *port source for slice 01*.
- **Rationale**: Existing references "04 §4", "04 §5a", "04 §6" stay valid with only the document name changing; "04 §3" becomes valid for the first time (FR-010).
- **Alternatives**: Renumber the merged UI doc 1..n (breaks ~20 references); keep design reference separate (violates SC-006).

## R4 — Rewriting references

- **Decision**: A fixed rewrite table ([contracts/reference-rewrite-rules.md](contracts/reference-rewrite-rules.md)): paths (`handover/0N-*.md`, `handover/assets/…`, `docs/ui-design-reference.md §N`, …) and short forms (`03 §4.1` → `technical-spec §4.1`, `(06)` → `(acceptance-criteria)`, `07 Q12` → `decisions Q12`). Applied by hand-reviewed search-and-replace per file (prose varies too much for blind regex), then verified by the validation script.
- **Rationale**: ~155 short references and ~70 path references; a table makes each rewrite deterministic and reviewable.
- **Alternatives**: Keep numeric prefixes in filenames to avoid rewriting short refs (violates FR-007).

## R5 — Validation

- **Decision**: One read-only PowerShell script `validate.ps1` (Windows primary shell), checks: (1) no `handover/` dir; (2) no `handover` text outside `specs/001-handover-reorg/` and `.git/`; (3) every relative Markdown link and every backticked repo path (`docs/…`, `assets/…`, `specs/…`, `components/…` excluded as future paths) resolves; (4) every short reference `<doc> §<n>` names an existing heading; (5) ID definitions counted per family; (6) SHA-256 of relocated files equals the manifest.
- **Rationale**: Turns SC-001…SC-004 into a repeatable command; reusable later if docs move again.
- **Alternatives**: markdown-link-check via npm (needs Node; doesn't understand "§" refs or IDs).
- **Note**: Backticked paths to *future* firmware files (`components/ui/…`, `main/…`, `tools/…`) are expected not to exist; the script skips paths under those roots.

## R6 — Dangling references found during research

| Where | Reference | Fix |
|---|---|---|
| `06-acceptance-criteria.md` AC-19 | "(05 §5)" — §5 is software versions | → `(hardware §8)` (known caveats / drift) |
| `03-technical-spec.md` §8, `04-ui-spec.md` §2/§5a, `assets/README.md` | "04 §3" palette tokens (`card`, `ok`, …) | resolved by inserted `ui-spec §3` |
| `docs/decisions.md` | "`04-ui-spec.md` refers to a palette in §3 that is not in the file" | reword: palette now in `ui-spec §3` |
| `handover/README.md` | "`components/lvgl__lvgl/demos/tea_timer/` in this repo" | reword: "in the legacy repository" |

## R7 — Ignore file

- **Decision**: `.gitignore` with `build/`, `build-host/`, `sdkconfig`, `sdkconfig.old`, `managed_components/`, `__pycache__/`, `*.pyc`, `.vscode/`, `.idea/`; `dependencies.lock` tracked (B11). Added in the baseline commit so build output never enters history.
