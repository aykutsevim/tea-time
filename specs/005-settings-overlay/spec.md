# Feature Specification: Settings Persistence and On-Device Overlay (Slice 04)

**Feature Branch**: `005-settings-overlay`

**Created**: 2026-11-28

**Status**: Draft

**Input**: User description: "slice 04 on new feat branch" — from `docs/slices/04-settings-overlay.md` (`/speckit-specify` prompt): configurable brew intervals on the device with persistent storage and live re-evaluation; milestone M4a in `docs/design/technical-spec.md §10`.

## Context

The default stage thresholds (`25 / 40 / 120 / 180` minutes) are an initial guess (`docs/product/decisions.md` Q7). Different offices brew different quantities and types of tea, so people need to adjust the four stage intervals directly on the device without reflashing, and those settings must survive power cuts.

Slice 03 delivered the Design B main screen with hard-coded default thresholds and an inert gear icon in the header. This slice activates the gear icon to open an on-device settings overlay, stores the four brew intervals (plus the sound-alert on/off preference in preparation for slice 05) in persistent device storage, and applies saved interval changes immediately to both the stage list and any running brew.

**Users**: office staff who tune the tea timing to their pot and preferences, and anyone checking or starting a brew afterward.

**Sources**:
- Configurable intervals and persistence rules: `docs/product/functional-spec.md` §3 (FR-4–FR-8), §7a (FR-31 storage), §8 (NFR-1, NFR-3).
- Acceptance criteria: `docs/product/acceptance-criteria.md` (AC-8, AC-9, AC-10 device part, AC-11, AC-12 device part, AC-29).
- Overlay layout, controls, palette and touch targets: `docs/design/ui-spec.md` §3, §5, §6, §7.
- Decisions: `docs/product/decisions.md` (Q7, Q8, D3, D4, D5, D8).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Edit brew intervals in the on-device overlay (Priority: P1)

Someone in the office taps the gear icon in the header to open the **"Demleme Süreleri"** overlay. They adjust any of the four stage thresholds — **Taze**, **Tam dem**, **Fazla demli**, and **Zift** — using `−` and `+` buttons, then press **Kaydet** to apply or **İptal** to back out without changing anything.

**Why this priority**: Adjusting intervals on the device is the primary capability of this slice (FR-4, FR-8).

**Independent Test**: Tap the gear icon, adjust all four rows with short taps and long presses, verify **İptal** discards changes, then adjust again and verify **Kaydet** closes the overlay and updates the main screen.

**Acceptance Scenarios**:

1. **Given** the main screen is displayed (idle or brewing), **When** the user taps the gear icon in the header, **Then** a centred modal card titled "Demleme Süreleri" appears over a dimmed backdrop that blocks taps to the main screen underneath, showing the four rows ("Taze", "Tam dem", "Fazla demli", "Zift") populated with the currently active minute values.
2. **Given** the settings overlay is open, **When** the user taps `−` or `+` on any row once, **Then** that row's displayed value decreases or increases by exactly 1 minute.
3. **Given** the settings overlay is open, **When** the user presses and holds `−` or `+`, **Then** the value repeats continuously in 1-minute steps and switches to 5-minute steps after 2 seconds of holding, stopping cleanly at the allowed bounds without wrapping (`docs/design/ui-spec.md §5`).
4. **Given** the user edited one or more values to a valid set, **When** the user presses **Kaydet**, **Then** the overlay closes, the new values become active, and the main screen updates within 1 second.
5. **Given** the user edited one or more values, **When** the user presses **İptal**, **Then** the overlay closes, all unsaved edits are discarded, nothing is written to storage, and the main screen keeps the previously saved values.

---

### User Story 2 - Reject invalid interval sets before saving (Priority: P1)

While editing the four thresholds, if a user sets values that are not strictly increasing (for example, Taze equal to or greater than Tam dem) or out of allowed range, the overlay immediately prevents saving and explains the problem in Turkish so broken settings can never be stored.

**Why this priority**: Invalid thresholds break brew-state transitions and must be prevented before reaching storage or the running brew (FR-5, AC-10).

**Independent Test**: Open the overlay, make `Taze >= Tam dem`, confirm **Kaydet** is disabled and the red error line appears, verify **İptal** still works, then fix the ordering and confirm **Kaydet** re-enables.

**Acceptance Scenarios**:

1. **Given** the settings overlay is open, **When** the user adjusts values so that `Taze >= Tam dem` (or any earlier threshold is greater than or equal to a later threshold), **Then** the **Kaydet** button becomes disabled and an error line in the danger colour explains in Turkish that the times must strictly increase (AC-10).
2. **Given** **Kaydet** is disabled due to an invalid set, **When** the user taps the disabled **Kaydet** button, **Then** nothing is saved and the overlay stays open (no partial save occurs — FR-5).
3. **Given** the overlay shows a validation error, **When** the user adjusts the values back into a valid strictly increasing set within range (`1 <= Taze <= 600`, `Taze < Tam dem < Fazla demli < Zift <= 1440`), **Then** the error line clears and **Kaydet** becomes enabled again.
4. **Given** the overlay shows a validation error, **When** the user presses **İptal**, **Then** the overlay closes and the previously saved valid values remain intact.

---

### User Story 3 - Persist saved settings across reboot and update the stage list (Priority: P1)

After saving new intervals (such as `1 / 2 / 3 / 4` minutes for quick testing or custom office timings), the main screen's stage list immediately displays the new `+N dk` offsets and those values remain in effect after a power cut or reboot.

**Why this priority**: Settings that vanish after a power cut force users to re-enter them every morning (FR-6, AC-9).

**Independent Test**: Save `1 / 2 / 3 / 4` minutes, verify the stage list updates, power-cycle the device, and verify both the stage list and reopened overlay still show `1 / 2 / 3 / 4` minutes.

**Acceptance Scenarios**:

1. **Given** the device is running with default intervals (`25 / 40 / 120 / 180`), **When** the user opens the overlay, changes the values to `1 / 2 / 3 / 4`, and presses **Kaydet**, **Then** within 1 second the main screen's stage list shows `+1 dk`, `+2 dk`, `+3 dk`, and `+4 dk` for Taze, Tam demi, Hâlâ güzel, and Zift (AC-9).
2. **Given** custom intervals were saved, **When** the device is power-cycled or rebooted, **Then** the device boots with those exact saved intervals displayed in the stage list and in the settings overlay (FR-6, AC-9).
3. **Given** the device boots with empty, unrecognised, or corrupted stored settings, **When** startup completes, **Then** the device loads the defaults (`25 / 40 / 120 / 180` minutes, sound on) cleanly without crashing and without writing to storage on boot (NFR-3, AC-29).

---

### User Story 4 - Apply threshold changes live to a running brew (Priority: P1)

If someone adjusts the intervals while tea is already brewing, the timer keeps counting from when the tea was started and the screen immediately re-evaluates the brew state, ring progress, countdown text, and stage list against the new thresholds.

**Why this priority**: People often tweak intervals after noticing how the current pot tastes; restarting the timer would lose track of actual brew time (FR-7, AC-11).

**Independent Test**: Set intervals to `1 / 5 / 10 / 15` minutes, start a brew, wait until FRESH past 2:00 elapsed (e.g. `2:15`), open settings, lower `Tam dem` to `2`, press **Kaydet**, and verify the state switches to PERFECT within 1 second without resetting elapsed time.

**Acceptance Scenarios**:

1. **Given** a brew is running in FRESH (for example, elapsed `2:15` with thresholds `1 / 5 / 10 / 15`), **When** the user lowers `Tam dem` to `2` (below the current elapsed time) and presses **Kaydet**, **Then** within 1 second the screen switches to PERFECT (chip, title, description, colours, ring arcs, marker, next-stage countdown, and stage list highlight) while elapsed time continues uninterrupted from `2:15` (FR-7, AC-11).
2. **Given** a brew is running in FRESH, **When** the user raises `Taze` above the current elapsed time and presses **Kaydet**, **Then** within 1 second the screen switches back to BREWING without resetting elapsed time.
3. **Given** a brew is running in BREWING, **When** the user lowers `Zift` below the current elapsed time and presses **Kaydet**, **Then** within 1 second the screen jumps directly to SPOILED with all ring arcs full and next text "—", while elapsed time keeps counting.
4. **Given** a brew is running, **When** the user opens the overlay, changes values, and presses **İptal**, **Then** elapsed time continued ticking behind the overlay and the brew state reflects the original unchanged thresholds.

---

### User Story 5 - Restore default intervals (Priority: P2)

A user who wants to undo custom timings presses **Varsayılan** in the settings overlay to restore the factory defaults (`25 / 40 / 120 / 180` minutes) in one step.

**Why this priority**: Gives users a safe, fast escape hatch back to standard timings without manually spinning all four rows (FR-6, AC-12).

**Independent Test**: Save non-default intervals (e.g. `1 / 2 / 3 / 4`), open the overlay, press **Varsayılan**, verify `25 / 40 / 120 / 180` are shown in the stage list and survive a reboot.

**Acceptance Scenarios**:

1. **Given** non-default intervals (such as `1 / 2 / 3 / 4`) are saved, **When** the user opens the settings overlay and presses **Varsayılan**, **Then** the thresholds are restored to `25 / 40 / 120 / 180` minutes, persisted to storage, the overlay closes, and the main screen stage list updates to `+25 dk`, `+40 dk`, `+120 dk`, `+180 dk` within 1 second (AC-12).
2. **Given** defaults were restored with **Varsayılan**, **When** the device is rebooted, **Then** the device still has `25 / 40 / 120 / 180` minutes active (FR-6).
3. **Given** a brew is running when **Varsayılan** is pressed, **When** the defaults are applied, **Then** the brew state re-evaluates immediately against `25 / 40 / 120 / 180` without restarting the timer (FR-7).
4. **Given** the sound alert preference was previously turned off, **When** the user presses **Varsayılan**, **Then** the four brew intervals reset to `25 / 40 / 120 / 180` while the saved sound alert preference remains off.

---

### User Story 6 - Persist sound alert preference in the overlay (Priority: P2)

The settings overlay includes a **"Sesli uyarı"** on/off switch so the sound preference can already be toggled and stored ahead of slice 05 (sound alerts). No sound plays in this slice, and the buzzer **Test** button stays hidden until sound playback exists.

**Why this priority**: Completes the overlay layout and settings storage schema in one pass so slice 05 only adds sound playback and reveals the Test button (FR-31).

**Independent Test**: Open the overlay on a clean device, confirm "Sesli uyarı" is on and no Test button is visible, switch it off and press **Kaydet**, reboot, reopen the overlay, and confirm the switch is still off.

**Acceptance Scenarios**:

1. **Given** the device boots with default settings, **When** the user opens the settings overlay, **Then** the "Sesli uyarı" switch is enabled (on) and no "Test" button is shown (FR-31).
2. **Given** the user toggles "Sesli uyarı" to off and presses **Kaydet**, **When** the device is rebooted and the overlay is reopened, **Then** "Sesli uyarı" is still off.
3. **Given** the user toggles "Sesli uyarı" and presses **İptal**, **When** the overlay is reopened, **Then** "Sesli uyarı" still shows its previously saved state and no storage write occurred.

---

### Edge Cases

- **No background storage writes (flash wear protection)**: Leaving the device idle or letting a brew run through all stages MUST perform zero writes to persistent storage; writes happen only when the user presses **Kaydet** or **Varsayılan** (NFR-3, AC-29).
- **Tapping outside the modal card**: Tapping the dimmed backdrop around the card MUST NOT pass through to the Start button, Sıfırla button, or header icons behind it.
- **Repeated taps on the gear icon**: Rapidly tapping the gear icon MUST open at most one overlay instance (never stacked overlays).
- **Spinner boundary clamping**: Holding `−` at `1 dk` or `+` at the row's maximum (`600 dk` for Taze; `1440 dk` for Tam dem, Fazla demli, and Zift) — including in 5-minute repeat mode — MUST clamp cleanly at the bound without underflowing or wrapping around.
- **Independent row adjustment through invalid intermediate states**: Adjusting one row across another row's value (e.g. lowering `Tam dem` from 40 to 20 before lowering `Taze` from 25 to 10) MUST be allowed during editing; the overlay shows the error and disables **Kaydet** until the full set is strictly increasing again.
- **Brew timer continuity while overlay is open**: While the user spends time editing settings during a running brew, the elapsed time continues advancing at 1 Hz in the background with zero drift or pause.
- **No-op save**: Pressing **Kaydet** without changing any value succeeds cleanly and closes the overlay without corrupting settings or disturbing a running brew.
- **Corrupted or incompatible stored settings**: If persisted data is missing, unreadable, contains out-of-range/unordered values, or carries an unknown version, the device falls back cleanly to defaults (`25 / 40 / 120 / 180`, sound on) without crashing and without writing until the user saves.
- **Turkish characters in overlay**: All Turkish characters in the overlay title, labels, buttons, and error messages (such as `İ`, `ı`, `ş`, `ğ`, `ü`, `ö`, `ç`) MUST render cleanly with zero missing-glyph boxes (AC-8).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Tapping the header gear icon MUST open a centred modal settings overlay titled "Demleme Süreleri" over a dimmed backdrop that blocks touches to the main screen behind it; its layout, card size, colours, and typography MUST follow `docs/design/ui-spec.md` §3, §5, and §7 (FR-8, D3, D4, D5).
- **FR-002**: The overlay MUST show four editable threshold rows — "Taze", "Tam dem", "Fazla demli", and "Zift" — each displaying its current working value in whole minutes (`N dk`) with dedicated `−` and `+` buttons (FR-4, FR-8).
- **FR-003**: A single tap on `−` or `+` MUST change that row's working value by 1 minute. Holding `−` or `+` MUST auto-repeat continuously and increase the step size to 5 minutes after 2 seconds of continuous hold, clamping cleanly at the row's minimum and maximum bounds without wrapping (`docs/design/ui-spec.md §5`).
- **FR-004**: Threshold validation MUST enforce whole-minute values within range (`1 <= Taze <= 600`, `Zift <= 1440`) and strict ordering (`Taze < Tam dem < Fazla demli < Zift`), reusing the single shared brew-threshold validation rules from slice 02 (FR-4, FR-5).
- **FR-005**: Whenever the working threshold set fails validation, the overlay MUST disable the "Kaydet" button and show a clear Turkish error message in the danger colour explaining the issue; once the working set becomes valid again, the error message MUST clear and "Kaydet" MUST be enabled. Invalid or partial threshold sets MUST NEVER be saved (FR-5, AC-10).
- **FR-006**: Pressing "Kaydet" while the working set is valid MUST persist all four thresholds atomically as one complete group (never partially) and persist any changed sound alert preference in the same save action, close the overlay, and update the main screen's stage list (`+N dk` offsets) within 1 second (FR-4, FR-5, FR-6, FR-31, AC-9).
- **FR-007**: Pressing "İptal" MUST discard all unsaved working edits (thresholds and sound preference), close the overlay, perform zero storage writes, and leave the active settings and any running brew unchanged (FR-8, NFR-3).
- **FR-008**: Pressing "Varsayılan" MUST restore the four brew thresholds to `25 / 40 / 120 / 180` minutes, persist them to device storage, close the overlay, and update the main screen within 1 second without changing the saved sound alert preference (FR-6, AC-12).
- **FR-009**: Saved thresholds and the sound alert preference MUST survive reboots and power loss. On boot with absent, corrupted, invalid, or version-incompatible stored data, the device MUST load defaults (`25 / 40 / 120 / 180` minutes, sound on) cleanly and MUST NOT write to storage until the user saves or restores defaults (FR-6, FR-31, NFR-3, AC-9, AC-29).
- **FR-010**: When thresholds are saved or reset to defaults while a brew is running, the device MUST re-evaluate the brew state, status texts, image, colours, ring arcs, marker, next-stage countdown, and stage list from the existing elapsed time within 1 second without restarting or resetting the timer (FR-7, AC-11).
- **FR-011**: The overlay MUST include a "Sesli uyarı" on/off switch (default: on) persisted via "Kaydet". The buzzer "Test" button MUST remain hidden in this slice, and no audio plays in this slice (FR-31).
- **FR-012**: Persistent device storage MUST be written ONLY on explicit user actions ("Kaydet" or "Varsayılan"), NEVER on boot, NEVER while idle, NEVER while brewing, and NEVER periodically; every write to persistent storage MUST emit a diagnostic log entry so flash-wear compliance can be verified (NFR-3, AC-29).
- **FR-013**: All user-visible Turkish text in the settings overlay (title, row labels, buttons, switch label, error messages) MUST live in the single application string table and render all required Turkish glyphs accurately with zero missing-glyph boxes (FR-2, AC-8).
- **FR-014**: Every interactive control in the overlay (`−`, `+`, "Varsayılan", "İptal", "Kaydet", and the sound switch) MUST have a touch target of at least 48×48 px, and opening, editing, saving, or closing the overlay MUST keep the UI and brew timer responsive with no visible stall longer than 100 ms (NFR-1, `docs/design/ui-spec.md §6`).
- **FR-015**: Rapid or repeated taps on the header gear icon MUST never open more than one settings overlay at a time.

### Key Entities

- **Brew thresholds**: The four cumulative brew stage boundaries in whole minutes — Taze (default 25, range 1–600), Tam dem (default 40), Fazla demli (default 120), and Zift (default 180, max 1440) — constrained to strictly increasing order (`Taze < Tam dem < Fazla demli < Zift`).
- **Persisted settings record**: Durable device configuration storing the four brew thresholds, the sound-alert enabled flag (default on), and a configuration version marker so unrecognised or corrupted records safely revert to defaults.
- **Overlay working copy**: Temporary unpersisted copy of the four thresholds and the sound-alert flag created when the overlay opens, edited interactively, validated continuously, and either committed on "Kaydet" or discarded on "İptal".

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: AC-9, AC-10 (on-device part), AC-11, AC-12 (on-device part), and AC-29 pass on the device.
- **SC-002**: A user can open the settings overlay, change all four intervals (for example, from `25 / 40 / 120 / 180` to `1 / 2 / 3 / 4` minutes), and save them in under 30 seconds using taps and long-press repeat.
- **SC-003**: 100 % of tested invalid threshold combinations (equal adjacent values, reversed ordering, out-of-range values) immediately disable "Kaydet", display a Turkish error line, and leave persisted values untouched.
- **SC-004**: 100 % of saved threshold and sound-preference updates survive 3 consecutive power cycles with exact values shown in the stage list and reopened overlay.
- **SC-005**: Changing thresholds during a running brew reflects the new state, ring, countdown, and stage list within 1 second in 100 % of trials, with 0 seconds of elapsed-time reset or drift.
- **SC-006**: Over a continuous 10-minute observation (5 minutes idle plus 5 minutes brewing without pressing "Kaydet" or "Varsayılan"), 0 persistent storage writes appear in the diagnostic log (AC-29), while every explicit "Kaydet" that changes settings, and every "Varsayılan" action, produces a logged write.
- **SC-007**: 0 missing-glyph boxes appear in any overlay text or validation error message (AC-8), and 100 % of overlay touch targets measure at least 48×48 px.
- **SC-008**: Opening, adjusting, saving, and dismissing the overlay introduces 0 visible UI stalls longer than 100 ms, and power-on to first idle frame remains under 2 seconds (NFR-1, NFR-2).

## Assumptions

- **Out of scope for this slice**: Web-based interval editing and REST endpoints (slice 08), audio alert playback, the "Çay hazır!" toast, the header mute toggle and overlay Test button (slice 05), Wi-Fi provisioning (slice 06), and SNTP time sync / time zone / brew-resume persistence across power cuts (slice 07).
- **Default intervals (Q7)**: Factory defaults remain `25 / 40 / 120 / 180` minutes (`docs/product/decisions.md` Q7).
- **Varsayılan button scope and flow**: Pressing "Varsayılan" immediately restores the four brew intervals to `25 / 40 / 120 / 180` minutes, persists them to storage, and closes the overlay (updating the main screen and any running brew within 1 s), without modifying the saved sound preference. This matches AC-12 and avoids ambiguity with "İptal".
- **Sound alert preference**: "Sesli uyarı" defaults to on (FR-31) and is persisted now so slice 05 reads the existing preference without a storage migration; the header sound icon stays inert until slice 05.
- **Design tokens and overlay styling**: The overlay uses the Design B · Gece Ocağı palette (`card`, `text_primary`, `text_secondary`, `muted`, `outline`, `danger`), 520×360 modal card with radius 14, and 50 % dark backdrop per `docs/design/ui-spec.md` §3, §5, and §7.
- **Validation reuse**: Threshold validation and brew state re-evaluation reuse the verified brew rules established in slice 02 rather than introducing a second rule set.
