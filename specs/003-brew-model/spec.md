# Feature Specification: Brew State Model (Slice 02)

**Feature Branch**: `003-brew-model`

**Created**: 2026-11-27

**Status**: Draft

**Input**: User description: "docs/slices/02-brew-model.md" — the slice's `/speckit-specify` prompt: the brew state model for the Tea Timer, turning "how long since the tea was brewed" into a brew state, a countdown to the next state, a stage progress value and an elapsed-time text; milestone M2 in `docs/design/technical-spec.md §10`.

## Context

The Tea Timer tells office staff whether the tea in the pot is brewing, fresh, perfect, over-steeped or spoiled. Every visible behaviour — the status text, colour and image, the "N dk" countdown, the progress bar, the elapsed clock, the sound alerts, the web status and the brew resume after a power cut — depends on one set of rules that map elapsed time to a state.

In the legacy app those rules were mixed into screen callbacks, used a millisecond counter that wraps after about 49 days, and could not be tested (legacy bugs B1, B8, B9 in `docs/legacy/legacy-analysis.md §5`). This slice defines the rules once, precisely at every boundary, so that later slices (main screen, settings, sound, clock, web) all use the same verified behaviour.

**Primary users**: the developers of slices 03–09, who consume these rules, and the office staff, who see their results. Source requirements: `docs/product/functional-spec.md §2–§4`, `docs/design/ui-spec.md §2`.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Correct brew state at every moment (Priority: P1)

Given whether a brew is running and how many seconds have passed since Start, the model returns exactly one of the six states, switching at the configured thresholds and never earlier or later.

**Why this priority**: The state drives text, colour, image and alerts; a state that switches a second early or late is a visible bug (AC-3).

**Independent Test**: Feed elapsed values around each threshold (−1 s, exactly, +1 s) with the default and with short test thresholds, and compare the returned state against the table in `docs/product/functional-spec.md §2`.

**Acceptance Scenarios**:

1. **Given** no brew is running, **When** the state is asked for with any elapsed value, **Then** it is IDLE (FR-1; idle is "not running", never a threshold — B8).
2. **Given** a running brew and default thresholds 25/40/120/180 min, **When** elapsed is 1499 s, 1500 s, 2399 s, 2400 s, 7199 s, 7200 s, 10799 s, 10800 s, **Then** the states are BREWING, FRESH, FRESH, PERFECT, PERFECT, OVER_STEEPED, OVER_STEEPED, SPOILED.
3. **Given** a running brew at 0 s, **When** the state is asked for, **Then** it is BREWING.
4. **Given** a running brew far past the spoiled threshold (e.g. 30 days, or the largest representable elapsed value), **When** the state is asked for, **Then** it is SPOILED and nothing overflows (FR-12, B1).

---

### User Story 2 - Countdown and progress toward the next stage (Priority: P1)

For a running brew the model reports how many seconds remain until the next state, which state that is, the remaining time as whole minutes rounded up (or "under one minute"), and how far the brew is through the current stage on a 0–1000 scale.

**Why this priority**: The main screen shows "Taze olmasına N dk" and a progress bar in every running state (FR-13, AC-4).

**Independent Test**: For elapsed values inside each stage and at its edges, check remaining seconds, next state, rounded minutes and progress.

**Acceptance Scenarios**:

1. **Given** default thresholds and elapsed 0 s, **When** the countdown is asked for, **Then** remaining is 1500 s, next is FRESH, minutes is 25, progress is 0.
2. **Given** elapsed 750 s, **When** asked, **Then** progress is 500 (half way through BREWING).
3. **Given** elapsed 1500 s (just entered FRESH), **When** asked, **Then** remaining is 900 s, next is PERFECT, progress is 0.
4. **Given** remaining 61 s, 60 s, 59 s, 1 s, **When** minutes are asked for, **Then** the results are 2, 1, "under one minute", "under one minute".
5. **Given** the brew is SPOILED or IDLE, **When** the countdown is asked for, **Then** there is no next state; progress is 1000 in SPOILED and 0 in IDLE.

---

### User Story 3 - Elapsed-time text (Priority: P1)

The model formats elapsed seconds for display: "MM:SS" below one hour, "H:MM:SS" from one hour, capped at 99:59:59.

**Why this priority**: The elapsed clock is the largest element on screen; its format is an acceptance criterion (AC-1, AC-5, FR-11).

**Independent Test**: Format a list of elapsed values and compare strings.

**Acceptance Scenarios**:

1. **Given** 0 s, 59 s, 61 s, 3599 s, **When** formatted, **Then** "00:00", "00:59", "01:01", "59:59".
2. **Given** 3600 s, 3661 s, 35999 s, 359999 s, **When** formatted, **Then** "1:00:00", "1:01:01", "9:59:59", "99:59:59".
3. **Given** any value above 359999 s, **When** formatted, **Then** "99:59:59" (the timer keeps counting, the display is capped — FR-12).
4. **Given** a text space too small for the result, **When** formatted, **Then** the output is safely truncated and never overruns.

---

### User Story 4 - Threshold validation (Priority: P1)

The model accepts or rejects a set of four thresholds as a whole and, when rejecting, says why, so the settings screen and web page can show a clear message without saving a partial set.

**Why this priority**: Invalid thresholds would make the state rules meaningless; validation is shared by the on-device overlay (slice 04) and the web API (slice 08) (FR-5, AC-10).

**Independent Test**: Validate the defaults, boundary values and each failure kind.

**Acceptance Scenarios**:

1. **Given** the defaults 25/40/120/180 min, **When** validated, **Then** they are accepted.
2. **Given** two equal thresholds or a decreasing pair (e.g. fresh 40, perfect 40), **When** validated, **Then** rejected with reason "not strictly increasing".
3. **Given** fresh = 0 min, fresh = 601 min, or spoiled = 1441 min, **When** validated, **Then** rejected with reason "out of range".
4. **Given** a threshold that is not a whole number of minutes (e.g. 1500 s + 30 s), **When** validated, **Then** rejected with reason "not whole minutes".
5. **Given** fresh = 1, perfect = 2, over = 3, spoiled = 4 min (the fast test set), or fresh = 600 and spoiled = 1440 min, **When** validated, **Then** accepted.

---

### User Story 5 - Which alert to play after a state change (Priority: P2)

Given the previous and the current state, the model says which state was newly entered, so the sound feature (slice 05) can play exactly one pattern — the final state's — even when a settings change jumps over several states.

**Why this priority**: Prevents double beeps and beeps on backwards changes (FR-32, AC-34); needed only from slice 05 on.

**Independent Test**: Compare pairs of states.

**Acceptance Scenarios**:

1. **Given** BREWING → FRESH, **When** asked, **Then** the answer is FRESH.
2. **Given** BREWING → OVER_STEEPED (a jump), **When** asked, **Then** the answer is OVER_STEEPED only.
3. **Given** the same state twice, a backwards change (PERFECT → FRESH after thresholds were lengthened), or any change to IDLE, **When** asked, **Then** there is no alert.
4. **Given** IDLE → BREWING (Start pressed), **When** asked, **Then** the answer is BREWING (slice 05 decides whether BREWING has a sound; default none).

### Edge Cases

- Elapsed exactly at a threshold belongs to the later state (e.g. elapsed = fresh → FRESH).
- Thresholds changed while running: the model is stateless, so the next query simply uses the new thresholds (FR-7); a jump backwards (e.g. FRESH → BREWING) is a valid result.
- Largest elapsed value the caller can pass: no overflow in state, countdown, progress or formatting.
- Invalid thresholds passed to state/countdown queries (callers should never do this): results must still be defined and safe (no crash, no division by zero); the documented behaviour is to treat them as given, and validation is the caller's gate.
- Zero-length output space for the elapsed text: nothing is written.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The model MUST define six states: IDLE, BREWING, FRESH, PERFECT, OVER_STEEPED, SPOILED (`docs/product/functional-spec.md §2`).
- **FR-002**: While not running, the state MUST be IDLE regardless of elapsed time. While running, the state MUST be a pure function of elapsed seconds and four cumulative thresholds measured from Start, with each threshold belonging to the later state (FR-1).
- **FR-003**: The default thresholds MUST be 25, 40, 120 and 180 minutes (FR-4, Q7).
- **FR-004**: A threshold set MUST be accepted only if fresh < perfect < over < spoiled, every value is a whole number of minutes, fresh is between 1 and 600 minutes, and spoiled is at most 1440 minutes; otherwise it MUST be rejected as a whole with one reason: not strictly increasing, out of range, or not whole minutes (FR-4, FR-5).
- **FR-005**: For every running state except SPOILED, the model MUST report the seconds remaining until the next threshold and the next state; for SPOILED and IDLE it MUST report that there is no next state (FR-13).
- **FR-006**: The model MUST convert remaining seconds to whole minutes rounded up, with a distinct "under one minute" result when fewer than 60 seconds remain (`docs/design/ui-spec.md §2`).
- **FR-007**: The model MUST report progress through the current stage as 0–1000, where 0 is the stage start and 1000 the stage end; SPOILED reports 1000 and IDLE reports 0 (FR-13).
- **FR-008**: The model MUST format elapsed time as "MM:SS" below one hour and "H:MM:SS" from one hour (hours without leading zero), capped at 99:59:59, and MUST never write beyond the provided text space (FR-11, FR-12).
- **FR-009**: The model MUST provide a stable, language-neutral identifier for each state for use by other parts of the product (e.g. the web status) — the Turkish texts are not part of the model.
- **FR-010**: Given a previous and a current state, the model MUST return the newly entered state only for a forward change into a running state, and "no alert" otherwise (FR-32).
- **FR-011**: All results MUST be defined for the whole range of elapsed values the caller can pass, with no overflow, wrap-around or division by zero (B1).
- **FR-012**: The model MUST NOT depend on the screen, timers, storage, networking or the device; it receives elapsed seconds and thresholds and returns values only (NFR-5, constitution II).
- **FR-013**: The behaviour above MUST be covered by automated tests that run on a development computer without the device, including every threshold at −1 s, exactly, and +1 s; every validation failure kind; the formatting examples; the rounding examples; and the alert examples (AC-26, constitution II).

### Key Entities

- **Brew state**: one of IDLE, BREWING, FRESH, PERFECT, OVER_STEEPED, SPOILED; has a stable identifier.
- **Threshold set**: four durations (fresh, perfect, over, spoiled), cumulative from Start, in whole minutes; valid or invalid with a reason.
- **Countdown**: remaining seconds, next state, remaining whole minutes or "under one minute".
- **Stage progress**: 0–1000 within the current stage.
- **Elapsed text**: "MM:SS" or "H:MM:SS", capped at 99:59:59.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100 % of the boundary cases (4 thresholds × 3 offsets, with default and fast test thresholds) return the state given in the functional spec table.
- **SC-002**: 100 % of the acceptance scenarios in this spec are covered by automated tests, and all pass on a development computer in under 10 seconds.
- **SC-003**: Every validation failure kind (not increasing, out of range, not whole minutes) and both range limits are rejected or accepted exactly as specified: 0 misclassified cases.
- **SC-004**: Formatting produces the exact expected text for all 10 listed examples (the 8 in US3 scenarios 1–2, plus 360000 s and the largest representable value from scenario 3, both "99:59:59").
- **SC-005**: The model can be built and tested with no device, screen, timer or network present (verified by building it alone on a computer).
- **SC-006**: Later slices (03, 04, 05, 07, 08) need 0 additional state rules of their own — they only call the model (checked by `/speckit-analyze` in those slices).

## Assumptions

- **Range reading of FR-4**: the functional spec's limits are read literally — fresh between 1 and 600 minutes, spoiled at most 1440 minutes, and perfect/over bounded only by strict ordering (so all values fall within 1–1440). The slice prompt wrote "fresh/perfect/over ≤ 600"; the literal table wins. Confirm in `/speckit-clarify` if a stricter limit is wanted.
- Elapsed time arrives as whole seconds from a monotonic source owned by the caller (slice 03); how it is measured, and resume after reboot (FR-14), are out of scope.
- "Under one minute" means fewer than 60 seconds remain; exactly 60 s is "1 dk".
- Progress uses integer arithmetic and rounds down (e.g. 1 s into a 1500 s stage is 0).
- No sound is defined for BREWING; the alert helper still reports it so slice 05 can decide (Q14 default: no Başlat click).
- Out of scope: timekeeping, persistence, screen, Turkish texts, sound playback.
