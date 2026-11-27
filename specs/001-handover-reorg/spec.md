# Feature Specification: Handover Pack Reorganisation (Slice 00)

**Feature Branch**: `001-handover-reorg`

**Created**: 2026-11-27

**Status**: Draft

**Input**: User description: "Slice 00, tidy up all the documents and resources in the handover folder, at the end there should be no handover folder"

## Context

The repository received a one-off handover pack (`handover/`, 41 files): seven numbered specification documents, a README, a `CLAUDE.md` template, source images and legacy image conversions, board datasheets, legacy application code and known-good board bring-up code. A roadmap with Spec Kit slice prompts was then written in `docs/` (`README.md`, `roadmap.md`, `decisions.md`, `ui-design-reference.md`, `slices/00…09`), and a `CLAUDE.md` was created from the template. Both refer to `handover/…` paths throughout.

A handover pack is a delivery format, not a project structure. Keeping it means two documentation roots, duplicated content (handover README vs docs README; open questions vs design decisions; UI spec vs UI design reference), and a folder whose name says "temporary". This slice turns the pack into the project's permanent documentation and resource layout, so every later slice (01–09) works from one place.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - One documentation home (Priority: P1)

A developer (or a coding agent) opening the repository finds all product, design, hardware and planning documentation under `docs/`, starting from a single entry page, and no `handover/` folder exists.

**Why this priority**: This is the request itself. Every later slice's `/speckit-specify` and `/speckit-plan` prompt points at these documents; they must have one stable location.

**Independent Test**: List the repository root: there is no `handover/` folder. Open `docs/README.md`: it explains the product in a few lines, gives the target summary, and links every document; each link opens an existing file.

**Acceptance Scenarios**:

1. **Given** the reorganised repository, **When** the root is listed, **Then** no `handover/` folder exists and the root contains only project-level items (`docs/`, `assets/`, `specs/`, `CLAUDE.md`, Spec Kit and tool folders, ignore/config files).
2. **Given** `docs/README.md`, **When** a reader follows the reading order, **Then** they reach the functional spec, acceptance criteria, decisions, technical spec, UI spec, hardware notes, legacy analysis, roadmap and slices, in that order, with no broken links.
3. **Given** the former handover README content (product summary, scope, target summary table, "how to start"), **When** looking for it after the change, **Then** it is part of `docs/README.md` and no longer a separate file.

---

### User Story 2 - Nothing lost, every reference still resolves (Priority: P1)

Every piece of information and every resource from the handover pack is still available after the move, and every reference to it — in `docs/`, in `CLAUDE.md`, and inside the moved documents themselves — points to the new location.

**Why this priority**: The pack is the only copy of the legacy code, datasheets and requirements; the legacy repository may not stay available. A broken reference in a slice prompt sends a later slice to the wrong source.

**Independent Test**: Compare an inventory of the original 41 files with the new layout: each file is either present at a documented new path, or merged into a named document (with its content verifiably included). Search the repository for `handover/`: no matches outside version history and this spec's folder.

**Acceptance Scenarios**:

1. **Given** the original pack, **When** the reorganisation is done, **Then** a mapping table (old path → new path or "merged into X") covering all 41 files exists in this feature's folder.
2. **Given** any repository file outside `specs/001-handover-reorg/`, **When** searched for the text `handover/` or `docs/handover`, **Then** there are no matches.
3. **Given** short cross-references used inside the documents (for example "see 03 §4.1", "05 §3", "04 §2", "02 §7a"), **When** they are read after the change, **Then** they name the new document (for example "technical-spec §4.1") and the section still exists with that number.
4. **Given** the original pack, **When** the reorganisation starts, **Then** the untouched pack is first preserved in version history, so the original can always be recovered.

---

### User Story 3 - Stable requirement and decision identifiers (Priority: P1)

All identifiers that slices and specs rely on — FR-1…FR-34, NFR-1…NFR-5, AC-1…AC-36, legacy bugs B1…B14, open questions Q1…Q15, design decisions D0…D12, milestones M1…M8 — keep the same IDs and meaning.

**Why this priority**: Slice prompts in `docs/slices/` and the future constitution trace work to these IDs. Renumbering would silently break traceability.

**Independent Test**: For each ID family, count occurrences of each definition before and after: every ID is defined exactly once, with unchanged wording of its requirement.

**Acceptance Scenarios**:

1. **Given** the functional spec and acceptance criteria, **When** compared before and after, **Then** requirement text is unchanged except for updated cross-reference targets and restored formatting.
2. **Given** the open questions (Q1–Q15) and design decisions (D0–D12), **When** consolidated, **Then** each keeps its ID, question, default and status, and appears in exactly one decisions document.

---

### User Story 4 - De-duplicated, consistent documents (Priority: P2)

Content that the handover and the roadmap work both cover lives in one document only: decisions (open questions + design-vs-spec decisions), UI (written UI spec + design reference extracted from the design canvas), and the entry page (handover README + docs README).

**Why this priority**: Two documents describing the same thing drift apart. The UI spec currently refers to a missing "§3 palette" and a private design link; the design reference fills that gap but lives elsewhere.

**Independent Test**: Read the UI document: it contains the layout, per-state values, palette, type scale, fonts and glyph ranges, overlay, toast, touch-target rules and UI state tables, with no reference to a missing section. Read the decisions document: Q and D entries are together, each with its default.

**Acceptance Scenarios**:

1. **Given** the consolidated UI document, **When** a reader looks for the colour palette, **Then** it is in the same document as the UI state tables, and the dangling "04 §3" reference is resolved.
2. **Given** the design canvas link, **When** it appears, **Then** it is kept as a reference to the visual source, and the document states that the written values are authoritative for implementation.
3. **Given** a document merged into another, **When** looking for its old file, **Then** the old file no longer exists and the mapping table says where its content went.

---

### User Story 5 - Resources placed for later slices (Priority: P2)

Images, datasheets, legacy code and board bring-up code sit where the slices that use them expect them: source images where the image-generation step of slice 03 reads them, board bring-up code where slice 01 ports it from, datasheets next to the hardware notes, and legacy-only material clearly marked as reference that must not be compiled or ported.

**Why this priority**: Slices 01 and 03 consume these resources; clear placement prevents accidental reuse of legacy code or posterised legacy images.

**Independent Test**: Open the resource folders: each has a short README stating what it holds, which slice uses it, and whether it is "source of truth", "port source" or "reference only".

**Acceptance Scenarios**:

1. **Given** the source PNGs, **When** the reorganisation is done, **Then** they live in a top-level `assets/images/` folder with the asset README (inventory, state→image map, conversion notes, licensing note).
2. **Given** the legacy LVGL 8 C arrays and the legacy app code, **When** placed, **Then** they are under a legacy reference area in `docs/`, labelled "reference only, do not compile or port", and nothing in them is in a build path.
3. **Given** the board bring-up code, **When** placed, **Then** it is under the legacy area labelled "port source for slice 01", with the porting notes kept.
4. **Given** the datasheets, **When** placed, **Then** they sit beside the hardware document with their index README, and the hardware document's links to them work.

---

### User Story 6 - Roadmap, slices and agent guidance updated (Priority: P2)

`CLAUDE.md`, `docs/roadmap.md`, `docs/decisions.md`, `docs/slices/00…09` and the slice prompts reference the new paths, and slice 00 in the roadmap describes what this feature actually did.

**Why this priority**: The next action after this slice is running `/speckit-constitution` and then `/speckit-specify` for slice 01 with prompts from these files; they must be correct when pasted.

**Independent Test**: Paste-check: every path mentioned in every slice prompt exists in the repository.

**Acceptance Scenarios**:

1. **Given** each `/speckit-specify`, `/speckit-plan` and `/speckit-constitution` prompt in `docs/slices/`, **When** every path in it is checked, **Then** each path exists.
2. **Given** `CLAUDE.md`, **When** read, **Then** it points to `docs/README.md` as the starting point and names the new locations of hardware notes, datasheets and the UI document.

### Edge Cases

- A document refers to another by number only (e.g. "see 06", "(05 §5)") rather than by path: these references must also be rewritten to the new document names.
- A reference points to a section that does not exist in the source (e.g. "04 §3", "05 §5" for the drift soak, which is actually §8): fix the target to the correct section and note the correction in the mapping table.
- Binary files (PNG, PDF) must move byte-identical; verify by checksum.
- The private design canvas link cannot be opened by every reader: the written UI document must be complete without it.
- Licensing-uncertain material (tea images, RDC Partner logo — Q6) keeps its licensing note in its new location.
- Spec Kit folders (`.specify/`, `.claude/`) and `specs/` must not be altered except for this feature's own files.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: After the change, the repository MUST NOT contain a `handover/` folder.
- **FR-002**: Before any file is moved, the original handover pack MUST be preserved in version history in its unmodified form.
- **FR-003**: Every one of the 41 handover files MUST be either relocated (binary files byte-identical) or merged into a named document; nothing may be dropped without a documented reason in the mapping table.
- **FR-004**: A mapping table (old path → new path / merged into / removed-with-reason) MUST be stored in `specs/001-handover-reorg/`.
- **FR-005**: All documentation MUST live under `docs/` with this information architecture:
  - `docs/README.md` — single entry point (product summary, scope, target summary, reading order, how to work with Spec Kit slices); absorbs the handover README.
  - `docs/product/` — functional specification, acceptance criteria, decisions (open questions Q1–Q15 merged with design decisions D0–D12).
  - `docs/design/` — technical specification, UI specification (merged with the UI design reference).
  - `docs/hardware/` — hardware document and `datasheets/` with its index.
  - `docs/legacy/` — legacy analysis, legacy app code, legacy LVGL 8 image arrays (reference only), board bring-up code (port source for slice 01), each with a README stating its status.
  - `docs/roadmap.md` and `docs/slices/` — unchanged location.
- **FR-006**: Source images and the asset README MUST live in a top-level `assets/` folder (`assets/images/`), as the source of truth for image generation in later slices.
- **FR-007**: Document file names MUST be descriptive (e.g. `functional-spec.md`), without the handover's numeric prefixes.
- **FR-008**: All requirement, criterion, bug, question, decision and milestone identifiers (FR-x, NFR-x, AC-x, B-x, Q-x, D-x, M-x) MUST keep their IDs and meaning; requirement wording MUST NOT change other than cross-reference targets.
- **FR-009**: Every cross-reference — path links and number-style references such as "03 §4.1" — in all repository files outside this feature's folder MUST point to the new document and an existing section.
- **FR-010**: Known dangling references in the pack MUST be resolved: the missing UI "§3" palette (now supplied by the merged UI design reference) and the AC-19 reference to hardware "§5" (the drift caveats are in §8).
- **FR-011**: The UI document MUST be complete without access to the private design canvas; the canvas link MAY remain as the visual reference.
- **FR-012**: `CLAUDE.md` MUST point to `docs/README.md` as the starting point and use the new paths; the `CLAUDE.md` template file MUST NOT remain as a separate file once its content is in `CLAUDE.md`.
- **FR-013**: `docs/roadmap.md`, `docs/README.md` and every file in `docs/slices/` MUST use the new paths; every path quoted in a slice prompt MUST exist.
- **FR-014**: Slice 00 in the roadmap and in `docs/slices/00-*.md` MUST describe this reorganisation, and keep the constitution step as the follow-up action of slice 00.
- **FR-015**: Material that must not be compiled or ported (legacy app, legacy C arrays) MUST be labelled as such in its folder README and MUST be outside any future build path.
- **FR-016**: Licensing notes for the tea images and logo (open question Q6) MUST stay attached to the assets in their new location.
- **FR-017**: The repository MUST have an ignore file suited to the planned firmware project, keeping the dependency lock file tracked (legacy bug B11).

### Key Entities

- **Handover file**: one of the 41 original files; attributes: old path, type (document, image, datasheet, code, template), fate (moved / merged / removed), new location.
- **Project document**: a permanent document under `docs/`; attributes: path, purpose, the ID families it defines, documents it references.
- **Cross-reference**: a link or number-style mention from one document to another; attributes: source file, original target, new target, section validity.
- **Identifier**: a stable ID (FR-x, NFR-x, AC-x, B-x, Q-x, D-x, M-x) defined in exactly one document.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 0 `handover/` folders in the repository, and 0 textual references to `handover/` or `docs/handover` outside this feature's folder.
- **SC-002**: 41 of 41 original files accounted for in the mapping table; 100 % of relocated binary files match their original checksums.
- **SC-003**: 100 % of links and number-style cross-references in `docs/`, `assets/` and `CLAUDE.md` resolve to an existing file and section.
- **SC-004**: Every ID in the ID families above is defined exactly once, and the count of defined IDs per family is the same before and after (FR 34, NFR 5, AC 36, B 14, Q 15, D 13).
- **SC-005**: A new contributor can find the functional spec, the hardware pin map and the slice 01 prompt from `docs/README.md` in under 2 minutes, following at most 2 links each.
- **SC-006**: No content duplicated between two documents for decisions, UI, or the entry page (each topic has exactly one home).

## Assumptions

- "Tidy up" means restructure and consolidate, not rewrite: requirement wording, defaults and decisions stay as they are; only locations, file names, merged duplicates and cross-references change.
- The original pack is preserved through a baseline commit made before the move (the repository has no commits yet). Committing and branch handling are confirmed with the user during implementation.
- The `CLAUDE.md` already created from the template is kept and updated; the template file itself is not needed afterwards.
- Board bring-up code stays a reference copy in `docs/legacy/` until slice 01 ports it into the firmware's own board component; it is not moved into a build path by this slice.
- The legacy LVGL 8 C arrays are kept (as reference only) rather than deleted, because they are the only record of the legacy conversions; slice 03 regenerates images from the PNGs.
- The design canvas link is the owner's own private artifact; it stays as a link, and its extracted values are the implementation source.
- Writing the constitution (`/speckit-constitution`) is a separate follow-up step of slice 00 and not part of this feature's deliverables.
- No firmware source, build files or Spec Kit configuration are created or changed by this feature, apart from the ignore file.
