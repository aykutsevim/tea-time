# Quickstart: Validate the handover reorganisation

## Prerequisites
- Windows PowerShell 5.1 (or Git Bash for the manual checks), git.
- Baseline commit exists and `specs/001-handover-reorg/manifest-before.sha256` was written **before** any move (implementation phase 1).

## 1. Run the validator

```powershell
powershell -ExecutionPolicy Bypass -File specs/001-handover-reorg/validate.ps1
```

Expected: every check prints `PASS`, exit code 0.

| Check | Proves | Spec |
|---|---|---|
| `NoHandoverDir` — `handover/` absent | FR-001 | SC-001 |
| `NoHandoverText` — no `handover` outside `specs/001-handover-reorg/`, `.git/` | FR-009, FR-012, FR-013 | SC-001 |
| `Layout` — every path in [contracts/target-layout.md](contracts/target-layout.md) exists; "must not exist" paths absent | FR-005, FR-006, FR-007 | — |
| `Checksums` — 29 byte-identical files match `manifest-before.sha256` at their new paths ([file-mapping.md](contracts/file-mapping.md)) | FR-003 | SC-002 |
| `Links` — relative Markdown links and backticked `docs/` / `assets/` / `specs/` paths resolve (future roots `components/`, `main/`, `tools/` skipped) | FR-009, FR-013 | SC-003 |
| `ShortRefs` — each `<short-name> §<n>` names an existing heading in that doc; no remaining `0[1-7] §` forms | FR-009, FR-010 | SC-003 |
| `Ids` — definition counts FR 34, NFR 5, AC 36, B 14, Q 15, D 13, M 8, each defined once ([data-model.md](data-model.md)) | FR-008 | SC-004 |

## 2. Manual checks

1. **History**: `git log --follow --oneline docs/hardware/datasheets/ST7262.pdf` shows the baseline commit (FR-002).
2. **Entry page**: open `docs/README.md`; reach the functional spec, the hardware pin map (`hardware §2`) and the slice 01 prompt in ≤ 2 clicks each (SC-005).
3. **UI completeness**: read `docs/design/ui-spec.md` without opening the canvas link: layout, palette, per-state colours, type scale, fonts, overlay, toast and touch targets are all present (FR-011).
4. **Legacy labels**: `docs/legacy/README.md` marks `app/` and `lvgl8_c_arrays/` "reference only — do not compile or port" and `board_bringup/` "port source for slice 01" (FR-015).
5. **Slice prompts**: in `docs/slices/01-board-bringup.md` and `03-main-screen.md`, every quoted `docs/…`/`assets/…` path opens (FR-013); `00-constitution.md` describes the reorganisation and keeps the constitution prompt (FR-014).
6. **Untouched**: `git diff --stat main -- .specify .claude` shows only `.specify/feature.json` (if any).

## 3. Expected result
All automated checks pass, the six manual checks hold, and the final commit on `001-handover-reorg` contains no `handover/` path.
