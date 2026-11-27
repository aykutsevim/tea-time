# Feature Specification: Main Screen (Slice 03)

**Feature Branch**: `004-main-screen`

**Created**: 2026-11-27

**Status**: Draft

**Input**: User description: "docs/slices/03-main-screen.md" — the slice's `/speckit-specify` prompt: the Tea Timer main screen, the one screen people in the office look at to know whether the tea in the pot is fresh; milestone M3 in `docs/design/technical-spec.md §10`.

## Context

This is the product. The legacy screen was a leftover widgets demo with ASCII-only Turkish, hard-to-read colours and extra tabs (legacy bugs B3–B7, B10 in `docs/legacy/legacy-analysis.md §5`). The new screen keeps only the timer, shows the brew state at a glance from across the room, and looks like the approved design (Design B · Gece Ocağı, dark theme — decisions D0).

Slices 01 and 02 delivered a working display with touch and the verified brew rules. This slice puts the real screen on the device, replacing the slice 01 placeholder and its diagnostics.

**Users**: office staff who brew the tea, anyone walking by who wants a glass, and the person who empties the pot.

**Sources**:
- Layout, palette, per-state values, type scale: `docs/design/ui-spec.md` §1 and §3.
- UI-state table (image, status colour, ring progress, next label, button enablement): `docs/design/ui-spec.md §2`.
- State texts, descriptions and images: `docs/product/functional-spec.md §2`.
- Design-vs-spec conflicts: `docs/product/decisions.md §2` (defaults D0–D12 are used, see Assumptions).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Start a brew (Priority: P1)

Someone who has just brewed tea taps the start button ("Demledim, başlat"). The screen starts counting from 00:00 once per second and changes to "Demleniyor..." with the light-tea image; the start button becomes unavailable and Sıfırla becomes available.

**Why this priority**: Without starting a brew nothing else on the screen has meaning (FR-9, FR-11).

**Independent Test**: Boot the device, check the idle screen, tap start, watch the first 10 seconds.

**Acceptance Scenarios**:

1. **Given** the device just booted, **When** the screen appears, **Then** it shows the idle state: teapot image, "Henüz demlenmedi", the idle description, elapsed "00:00", start available, Sıfırla unavailable (AC-1).
2. **Given** the idle screen, **When** start is tapped, **Then** within 1 s the screen shows "Demleniyor...", the light-tea image, the BREWING chip and colours; elapsed counts 00:01, 00:02, … at one step per second; start becomes unavailable and Sıfırla available (AC-2).
3. **Given** a running brew, **When** the unavailable start button is tapped, **Then** nothing changes (the brew is not restarted — D1).

---

### User Story 2 - See the brew state at a glance (Priority: P1)

Anyone walking by sees, from the colour, image, chip and title, whether the tea is brewing, fresh, perfect, over-steeped or spoiled, and reads how long until the next stage and how far through the current stage the brew is.

**Why this priority**: This is the reason the device exists (FR-1, FR-3, FR-13).

**Independent Test**: With short test thresholds (1/2/3/4 min), start a brew and observe every transition and the countdown in each state.

**Acceptance Scenarios**:

1. **Given** a running brew, **When** elapsed reaches each threshold (±1 s), **Then** chip, title, description, colours and image change exactly as in the functional-spec §2 table and ui-spec §3.1: FRESH, PERFECT and OVER_STEEPED share the red-tea image; SPOILED shows the dark-tea image (AC-3).
2. **Given** each running state except SPOILED, **When** the screen is read, **Then** the current stage arc on the ring fills toward the next threshold and the next line shows the text for that state — "Taze olmasına N dk", "Tam demine N dk", "Bayatlamasına N dk", "Zift olmasına N dk" — with N the remaining minutes rounded up, and "1 dk'dan az" in the last minute (AC-4, ui-spec §2).
3. **Given** the SPOILED state, **When** the screen is read, **Then** all ring arcs are full, the chip shows the warning icon in the danger colour, and the next text is "—" (AC-4).
4. **Given** the idle state, **When** the screen is read, **Then** all ring arcs are empty with no marker and the next line reads "Demleyince düğmeye dokun, gerisini ben takip ederim." (ui-spec §1.2).
5. **Given** a brew running past one hour, **When** elapsed passes 59:59, **Then** it shows 1:00:00 and continues in H:MM:SS (AC-5); past SPOILED it keeps counting (AC-7), with the display capped at 99:59:59.

---

### User Story 3 - Reset (Priority: P1)

The person who empties the pot taps Sıfırla and the screen returns to the idle state immediately.

**Why this priority**: Without reset, the next brew cannot start (FR-10).

**Independent Test**: Reset from BREWING and from SPOILED; check every element returns to idle.

**Acceptance Scenarios**:

1. **Given** any running state, **When** Sıfırla is tapped, **Then** within 1 s the screen shows the full idle state again (image, chip, title, description, colours, elapsed "00:00", empty ring without marker, idle next text), start becomes available and Sıfırla unavailable (AC-6).
2. **Given** a reset just happened, **When** start is tapped, **Then** a new brew starts from 00:00.
3. **Given** the idle state, **When** the unavailable Sıfırla is tapped, **Then** nothing happens (no confirmation dialog in v1 — Q4).

---

### User Story 4 - Turkish text reads correctly (Priority: P2)

Every Turkish character on the screen renders correctly: ş ğ ı İ ç ö ü â and the capitals Ş Ğ Ç Ö Ü, with no empty boxes or substitutions.

**Why this priority**: The legacy app had ASCII-only Turkish (B7); correct text is a basic quality bar (AC-8), but the screen is usable without it.

**Independent Test**: Visit all six states and inspect every text; a developer test view shows a line containing every required glyph.

**Acceptance Scenarios**:

1. **Given** each of the six states, **When** every visible text is inspected, **Then** all characters render as intended (e.g. "Artık İçme!", "Hâlâ güzel, içilir!", "DEMLENİYOR", "Sıfırla") with no boxes (AC-8).
2. **Given** the glyph test line (developer build option), **When** shown, **Then** "ş ğ ı İ ç ö ü â Ş Ğ Ç Ö Ü — →" renders completely.

---

### User Story 5 - Whole-brew ring and stage list (Priority: P2)

Everyone sees the whole brew as five stages — Demleniyor, Taze, Tam demi, Hâlâ güzel, Zift — twice: as five arcs of the ring around the image (each filling as its stage progresses, with a marker at the current position) and as a five-row list (dot, name, start offset, clock time) with the current stage highlighted.

**Why this priority**: It answers "when will it be ready / spoiled?" without arithmetic (D8; AC-9 later refers to the list as the footer legend), but the main state area already conveys the essentials.

**Independent Test**: With short test thresholds, observe the ring and the stage list through a whole brew.

**Acceptance Scenarios**:

1. **Given** the idle state, **When** the ring and list are read, **Then** all arcs are empty with no marker, no row is highlighted, all dots are hollow, and each row shows its start offset ("+0 dk", "+25 dk", "+40 dk", "+120 dk", "+180 dk" with defaults) and "—" for clock time.
2. **Given** a running brew, **When** the ring and list are read, **Then** completed stages' arcs are full and their dots filled, the current stage's arc shows its progress, the marker sits at the current position, and the current row is highlighted with its name in the stage colour and "şimdi" instead of the offset; future stages are empty and muted.
3. **Given** the SPOILED state, **When** the ring and list are read, **Then** all arcs are full and the Zift row is current.

---

### User Story 6 - Header row reserved for later features (Priority: P3)

The header row shows a not-yet-synced date/time area and the settings, sound and Wi-Fi icons in their final places next to the clock, so later slices only add behaviour (no logo — D2).

**Why this priority**: Needed for the final layout and touch-target check; the icons do nothing yet.

**Independent Test**: Inspect the header; tap each icon.

**Acceptance Scenarios**:

1. **Given** any state, **When** the header row is read, **Then** it shows "Saat senkronize edilmedi" in the weekday line, "--" as the date and "--:--" as the clock, and no logo.
2. **Given** the settings, sound and Wi-Fi icons, **When** each is tapped, **Then** nothing happens and the brew is not affected; each icon's touch area is at least 56×56 px. The Wi-Fi icon shows the "not configured" look.

### Edge Cases

- Rapid repeated taps on start or Sıfırla: exactly one start or one reset happens; no double transitions.
- A tap on Sıfırla exactly at a threshold second: the screen ends in idle, never in a mixed state.
- Brew left running for days: elapsed stays at 99:59:59, state stays SPOILED, ring and list stay full; no visual glitches.
- Touch outside any button (e.g. on the image): no effect.
- The screen is redrawn only where something changed; it must not flicker or redraw everything every second.
- No touch input available (touch controller failed at boot, slice 01 behaviour): the screen still shows the idle state correctly.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The device MUST show a single main screen with no tabs; the layout, sizes and colours MUST follow `docs/design/ui-spec.md` §1 and §3 (Design B · Gece Ocağı, dark theme) with the decisions D0–D12.
- **FR-002**: The screen MUST show, for the current state, the chip, title, description, image and colours given by `docs/product/functional-spec.md §2` and `docs/design/ui-spec.md §3.1`; the state MUST come from the slice 02 brew model (no second set of rules).
- **FR-003**: The start button ("Demledim, başlat") MUST start a brew from zero; it MUST be unavailable while a brew runs. Sıfırla MUST stop the brew and return to idle; it MUST be unavailable while idle (FR-9, FR-10, D1, Q4).
- **FR-004**: The elapsed time MUST show "00:00" when idle, "MM:SS" below one hour and "H:MM:SS" from one hour, capped at 99:59:59, and MUST advance by exactly one second per second without visible jitter; it keeps counting past SPOILED (FR-11, FR-12, D6).
- **FR-005**: In every running state except SPOILED the screen MUST show the current stage's progress on the ring and the next-stage text with N = remaining whole minutes rounded up, or "1 dk'dan az" under one minute; SPOILED MUST show all arcs full, the warning chip and "—"; idle MUST show empty arcs, no marker and the idle hint text (FR-13, D7, D8).
- **FR-006**: The stage list MUST show five rows: per stage a dot (hollow / filled), the stage name (highlighted when current, normal when done, muted when future), the start offset in minutes or "şimdi" when current, and the clock time "—" (clock not available in this slice); the ring MUST show the same stage progress as five arcs with a position marker while running (D8).
- **FR-007**: The header row MUST show the not-synced weekday/date text and "--:--", and the settings, sound and Wi-Fi icons with touch areas of at least 56×56 px that have no effect in this slice; no logo (D2, D3, D11).
- **FR-008**: All visible text MUST render every Turkish character correctly (ş ğ ı İ ç ö ü â Ş Ğ Ç Ö Ü), plus "—" and "→" (AC-8).
- **FR-009**: All user-visible strings MUST come from one string table (functional-spec FR-2), so texts can be changed in one place.
- **FR-010**: State changes (including resets) MUST be visible within 1 second; the screen MUST stay responsive to touch at all times (NFR-1).
- **FR-011**: The first frame of the idle screen MUST appear within 2 seconds of power-on (NFR-2).
- **FR-012**: The thresholds in this slice MUST be the defaults 25/40/120/180 min; a build option MUST allow 1/2/3/4 min for testing.
- **FR-013**: All touch targets MUST be at least 48×48 px; buttons follow `docs/design/ui-spec.md §6`.
- **FR-014**: The slice 01 developer diagnostics (touch readout, backlight test button, placeholder text) MUST be removed.
- **FR-015**: Images MUST be produced from the source images in `assets/images/` by a repeatable process, one image per state group, so the posterised and duplicated legacy conversions are not used (B3, D9).

### Key Entities

- **Brew session**: whether a brew is running and when it started (monotonic time); elapsed seconds derive from it. Not persisted in this slice.
- **Display state**: the brew state plus everything shown for it — chip, title, description, image, colours, next text, ring arcs and marker, stage list rows.
- **String table**: every user-visible Turkish text, in one place.
- **Visual assets**: four tea images (idle, brewing, ready, spoiled), derived from `assets/images/` (backgrounds keyed, scaled to 156 px); generated fonts covering the Turkish character set.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: AC-1 through AC-8 pass on the device with the 1/2/3/4-minute test thresholds.
- **SC-002**: Each state change and each reset is visible within 1 second of the triggering moment in 100 % of observed transitions (at least one full brew through all six states plus three resets).
- **SC-003**: Over a 10-minute observation the elapsed time advances by exactly 600 seconds, with no skipped or repeated second visible.
- **SC-004**: Photos of all six states match the design canvas (Design B, artboard `B_Ekran`) in layout, colours, image and text placement, with only the documented D0–D12 differences.
- **SC-005**: 0 missing-glyph boxes across all six states and the glyph test line.
- **SC-006**: The first frame appears in under 2 seconds from power-on.
- **SC-007**: Every touchable element measures at least 48×48 px; header icon touch areas measure at least 56×56 px.
- **SC-008**: A person standing 3 m from the screen can name the current state (from colour, image or title) correctly in at least 9 of 10 trials.

## Assumptions

- **Design decisions D0–D12** (`docs/product/decisions.md §2`): the owner chose **Design B · Gece Ocağı** (dark) on 2026-11-27, with DM Sans + DM Mono, no logo, and gear/sound/Wi-Fi next to the clock. Start stays disabled while brewing (D1), spec elapsed format (D6) and "next" texts (D7) are kept; the ring and stage list are adopted (D8); image backgrounds are keyed and drawn on the state halo colour (D9); chip as coloured text (D10); weekday/date left, clock right (D11); no image fade (D12).
- The brew is measured with a monotonic clock from the moment start is tapped; it is not resumed after a reboot (slice 07) and nothing is stored (slice 04).
- No sound, no settings overlay, no Wi-Fi, no real clock in this slice; the header icons and clock area are placeholders with their final look.
- The tea images may be used for internal deployment; public release still needs a rights check (assets/README.md). The logo is not shown (Q6 resolved).
- The glyph test line is a developer build option, not visible in normal builds.
- SC-008 is checked informally by the team in the office during device validation.
