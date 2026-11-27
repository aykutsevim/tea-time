# Data Model: Handover Pack Reorganisation

## Entities

### HandoverFile
| Field | Values / rule |
|---|---|
| `old_path` | one of the 41 paths under `handover/` (complete list: [contracts/file-mapping.md](contracts/file-mapping.md)) |
| `kind` | `document` · `image` · `datasheet` · `code` · `template` |
| `fate` | `moved` · `merged` · `removed` (removed requires a reason; none expected) |
| `new_path` | required when `fate = moved`; must match [contracts/target-layout.md](contracts/target-layout.md) |
| `merged_into` | required when `fate = merged` |
| `sha256_before` | recorded in `manifest-before.sha256` |

**Rules**: `moved` binaries and code → `sha256_after == sha256_before`. Every `old_path` appears exactly once in the mapping. **State**: `untracked` → `committed (baseline)` → `moved | merged` → `validated`.

### ProjectDocument
| Field | Rule |
|---|---|
| `path` | under `docs/`, `assets/`, or `CLAUDE.md` |
| `short_name` | used in short references: `functional-spec`, `acceptance-criteria`, `decisions`, `technical-spec`, `ui-spec`, `hardware`, `legacy-analysis` |
| `defines_ids` | ID families this document defines (below) |
| `sections` | numbered headings (`## N.` / `### N.N`); referenced sections must exist |

### CrossReference
| Field | Rule |
|---|---|
| `source_file`, `line` | where it appears |
| `form` | `path-link` (`[x](../design/ui-spec.md)`), `backtick-path` (`` `docs/design/ui-spec.md` ``), `short-ref` (`technical-spec §4.1`, `decisions Q12`) |
| `target_doc`, `target_section` | after rewrite: file exists; section heading exists |

### Identifier
Defined exactly once, referenced anywhere.

| Family | Range | Count | Defining document (after) |
|---|---|---|---|
| FR (product) | FR-1 … FR-34 | 34 | `docs/product/functional-spec.md` |
| NFR | NFR-1 … NFR-5 | 5 | `docs/product/functional-spec.md` |
| AC | AC-1 … AC-36 | 36 | `docs/product/acceptance-criteria.md` |
| B (legacy bugs) | B1 … B14 | 14 | `docs/legacy/legacy-analysis.md` |
| Q (open questions) | Q1 … Q15 | 15 | `docs/product/decisions.md` §1 |
| D (design decisions) | D0 … D12 | 13 | `docs/product/decisions.md` §2 |
| M (milestones) | M1 … M8 | 8 | `docs/design/technical-spec.md` §10 |

Spec Kit's own `FR-001…` IDs inside `specs/*/spec.md` are a separate namespace and are not counted.

## Relationships

- `HandoverFile (merged)` → one `ProjectDocument`.
- `ProjectDocument` 1—n `CrossReference` (as source) and 1—n `CrossReference` (as target).
- `Identifier` n—1 `ProjectDocument` (definition).
