# Contract: Reference rewrite rules

Apply to every `.md` file in `docs/`, `assets/`, and to `CLAUDE.md`. Not applied to code files in `docs/legacy/` (byte-identical) or to `specs/001-handover-reorg/`.

## 1. Short-name table

| Old number | Old file | Short name (new) | New path |
|---|---|---|---|
| 01 | `01-legacy-analysis.md` | `legacy-analysis` | `docs/legacy/legacy-analysis.md` |
| 02 | `02-functional-spec.md` | `functional-spec` | `docs/product/functional-spec.md` |
| 03 | `03-technical-spec.md` | `technical-spec` | `docs/design/technical-spec.md` |
| 04 | `04-ui-spec.md` | `ui-spec` | `docs/design/ui-spec.md` |
| 05 | `05-hardware.md` | `hardware` | `docs/hardware/hardware.md` |
| 06 | `06-acceptance-criteria.md` | `acceptance-criteria` | `docs/product/acceptance-criteria.md` |
| 07 | `07-open-questions.md` | `decisions` | `docs/product/decisions.md` |

## 2. Rewrite forms

| Form (old) | Example old | New |
|---|---|---|
| Short ref with section | `03 §4.1`, `(05 §3)`, `see 02 §4.4` | `technical-spec §4.1`, `(hardware §3)`, `see functional-spec §4.4` |
| Short ref, doc only | `see 06`, `(see 03)` | `see acceptance-criteria`, `(see technical-spec)` |
| Question ref | `07 Q12`, `see Q4` | `decisions Q12`, `see Q4` (unchanged when no doc number) |
| Path in prose / backticks | `handover/03-technical-spec.md §10` | `docs/design/technical-spec.md §10` |
| Path for old target layout | `docs/handover/…` | the new path from §1 / file-mapping |
| Relative Markdown link inside moved docs | `[02-functional-spec.md](02-functional-spec.md)` | `[functional-spec.md](../product/functional-spec.md)` (relative to the new location) |
| Assets | `handover/assets/images/` · `assets/lvgl8_c_arrays/` | `assets/images/` · `docs/legacy/lvgl8_c_arrays/` |
| Datasheets | `handover/datasheets/`, `datasheets/` (from 05) | `docs/hardware/datasheets/`, `datasheets/` (relative from hardware.md) |
| Reference code | `handover/reference/board_bringup/` · `reference/legacy_app/` | `docs/legacy/board_bringup/` · `docs/legacy/app/` |
| Merged docs | `docs/decisions.md` (D#) · `docs/ui-design-reference.md §N` | `docs/product/decisions.md` (D#) · `docs/design/ui-spec.md` §(map below) |

## 3. Section map for merged documents

### `docs/design/ui-spec.md`
| Section | Source |
|---|---|
| §1 Layout | `04-ui-spec §1` (canvas link + "written values are authoritative") + `ui-design-reference §1` |
| §2 UI states | `04-ui-spec §2` (unchanged) |
| §3 Palette, per-state values, type scale | `ui-design-reference §2` (→ §3.1), `§3` (→ §3.2), `§4` (→ §3.3) |
| §4 Fonts | `04-ui-spec §4` (unchanged) |
| §5 / §5a / §6 | `04-ui-spec` (unchanged) |
| §7 Elements not in the design | `ui-design-reference §5` |

Rewrites: `ui-design-reference.md §1` → `ui-spec §1`; `§2` → `ui-spec §3.1`; `§3` → `ui-spec §3.2`; `§2–3` → `ui-spec §3.1–3.2`; `§4` → `ui-spec §3.3`; `§5` → `ui-spec §7`.

### `docs/product/decisions.md`
| Section | Source |
|---|---|
| §1 Open questions (Q1–Q15) | `07-open-questions.md` table, verbatim |
| §2 Design decisions (D0–D12) | `docs/decisions.md` table, verbatim except references |

### `docs/README.md`
Sections: What this is · Target summary · Reading order · Working with slices (Spec Kit loop) · Folder map.

## 4. Specific corrections (research R6)

- AC-19 `(05 §5)` → `(hardware §8)`.
- `technical-spec` §3 tree: `docs/handover/  # this pack` → `docs/  # product, design, hardware, legacy docs` and `assets/images  # source PNGs`; image line "generated from docs/handover/assets/images" → "generated from assets/images".
- Former handover README "legacy app (`components/lvgl__lvgl/demos/tea_timer/` in this repo)" → "in the legacy repository".
- `decisions` §2 intro: "palette in §3 that is not in the file" → "the palette is now `ui-spec §3`".
- `CLAUDE.md`: "full specs are in `docs/handover/`" → "start at `docs/README.md`".
