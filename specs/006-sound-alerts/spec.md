# Feature Specification: Sound and Visual Alerts (Slice 05)

**Feature Branch**: `006-sound-alerts`

**Created**: 2026-11-28

**Status**: Draft

**Input**: User description: "Slice 05 on new feat branch" — from `docs/slices/05-sound-alerts.md` (`/speckit-specify` prompt): sound and visual alerts when tea reaches key brew stages, mute toggle, overlay Test button, and optional quiet-hours rule; milestone M4b in `docs/design/technical-spec.md §10`.

## Context

People in the office do not watch the tea timer screen continuously; they need an audible cue when tea becomes ready, reaches peak steep, or spoils (`docs/product/decisions.md` Q8). Because the display board has no built-in speaker or buzzer, sound alerts drive an external 3.3 V piezo buzzer plugged into the board's sensor header (`docs/hardware/hardware.md §2a`).

Slice 04 added the settings overlay with the persisted **"Sesli uyarı"** switch and reserved space for the Test button, while leaving the header speaker icon inert. This slice adds non-blocking alert tones on state transitions, the full-width **"Çay hazır!"** toast with tap-anywhere acknowledgement, the working header mute toggle, the overlay **Test** button, transition-suppression rules, and optional quiet-hours logic ready to activate once internet clock sync lands in slice 07.

**Users**: office staff working away from the screen who rely on hearing when tea is ready, anyone nearby who taps the screen to acknowledge the alert, and the person setting up or muting the device.

**Sources**:
- Sound alerts, patterns, toast, mute, suppression, and quiet hours: `docs/product/functional-spec.md` §7a (FR-29–FR-34), §8 (NFR-1, NFR-3).
- Acceptance criteria: `docs/product/acceptance-criteria.md` (AC-8, AC-29, AC-31–AC-36; web endpoint part of AC-35 deferred to slice 08).
- Visual toast, header mute icon, and overlay Test button: `docs/design/ui-spec.md` §5, §5a, §6, §7.
- Decisions: `docs/product/decisions.md` (Q8, Q14, Q15, D3).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Repeating "Tea is ready" alert and toast on entering FRESH (Priority: P1)

When a running brew enters the **FRESH** stage, the buzzer plays three short beeps repeated every 10 seconds and a large **"Çay hazır!"** banner appears across the middle of the screen. Anyone nearby can tap anywhere on the screen to silence the buzzer and dismiss the banner without accidentally pressing buttons underneath; if nobody touches the screen, both stop on their own after 1 minute.

**Why this priority**: Letting people know the tea is ready to drink is the core purpose of sound alerts (FR-29, FR-30, AC-31).

**Independent Test**: Set short intervals (`1 / 2 / 3 / 4` min), start a brew, wait for FRESH (60 s), verify 3-beep pattern repeating every 10 s and the **"Çay hazır!"** toast, verify one touch stops both without pressing buttons underneath; repeat once without touching and confirm auto-stop after 1 minute.

**Acceptance Scenarios**:

1. **Given** a running brew with sound enabled, **When** elapsed time reaches `Taze` (entering FRESH), **Then** within 1 second the buzzer plays 3 short beeps (150 ms on / 150 ms off) and a full-width, 120 px high centred toast reading `"Çay hazır!"` appears in the FRESH accent colour (`#F07F3C`, dark text) (AC-31, `docs/design/ui-spec.md §5a`).
2. **Given** the FRESH alert is active and unacknowledged, **When** 10 seconds pass, **Then** the 3-short-beep pattern repeats every 10 seconds while the toast stays visible (FR-29, AC-31).
3. **Given** the `"Çay hazır!"` toast is visible (even over the Sıfırla button or header icons), **When** the user touches anywhere on the screen, **Then** the toast disappears and the buzzer stops immediately, and that touch does NOT activate Sıfırla, the gear icon, or any control underneath (FR-30, AC-31).
4. **Given** the FRESH alert is active and nobody touches the screen, **When** 1 minute passes, **Then** both the repeating buzzer and the `"Çay hazır!"` toast stop automatically, and the main screen remains in FRESH (FR-29, FR-30, AC-31).

---

### User Story 2 - One-shot alerts on PERFECT and SPOILED, and silence on Sıfırla (Priority: P1)

When tea reaches **PERFECT** steep, the buzzer plays two short beeps once; when tea becomes **SPOILED**, it plays one long beep once. Pressing **Sıfırla** immediately silences any active sound.

**Why this priority**: Distinguishes peak steep and spoiled tea from the "ready" alarm, and ensures reset always stops noise immediately (FR-29, FR-30, AC-32).

**Independent Test**: Run a short brew (`1 / 2 / 3 / 4` min) through PERFECT (2 min) and SPOILED (4 min); verify each tone plays once with no toast, verify no sound on OVER_STEEPED or Başlat, and verify **Sıfırla** interrupts an active beep immediately.

**Acceptance Scenarios**:

1. **Given** a running brew with sound enabled, **When** the brew enters PERFECT, **Then** the buzzer plays 2 short beeps (150 ms on / 150 ms off) once, with no toast (AC-32).
2. **Given** a running brew with sound enabled, **When** the brew enters SPOILED, **Then** the buzzer plays 1 long beep (800 ms) once, with no toast (AC-32).
3. **Given** the idle screen or a running brew, **When** the user taps **Demledim, başlat** or when the brew enters BREWING or OVER_STEEPED, **Then** no sound plays (Q14, FR-29).
4. **Given** any alert tone or repeating FRESH alert is active, **When** the user taps **Sıfırla** (after dismissing the toast, or during a PERFECT/SPOILED beep), **Then** all sound stops immediately and the screen returns to idle (FR-30).

---

### User Story 3 - Mute sound from the header icon or settings overlay (Priority: P2)

Anyone in the office can silence sound alerts with a single tap on the header speaker icon or via the **"Sesli uyarı"** switch in the settings overlay. When muted, the header shows a muted-speaker icon, no beeps play, the **"Çay hazır!"** visual toast still appears, and the mute choice survives power cuts.

**Why this priority**: Offices often need temporary or permanent quiet without unplugging hardware (FR-31, AC-33).

**Independent Test**: Tap the header speaker icon to mute, confirm the icon switches to muted, run a brew through FRESH/PERFECT/SPOILED confirming silence with the FRESH toast still appearing, power-cycle and confirm mute persists, then toggle back on via the settings overlay and confirm the header icon updates.

**Acceptance Scenarios**:

1. **Given** sound alerts are enabled, **When** the user taps the header speaker icon (touch target ≥56×56 px), **Then** sound alerts turn off, the setting is persisted to device storage, and the header icon changes immediately to a muted speaker in the muted colour (FR-31, AC-33, D3).
2. **Given** sound alerts are off, **When** a running brew enters FRESH, PERFECT, or SPOILED, **Then** no buzzer sound plays on any transition, while the `"Çay hazır!"` toast STILL appears when entering FRESH and still dismisses on touch or after 1 minute (AC-33).
3. **Given** sound alerts were muted from the header icon (or from the settings overlay), **When** the device is power-cycled, **Then** the device boots with sound alerts still off and the muted icon shown in the header (FR-31, AC-33).
4. **Given** sound alerts are toggled in the settings overlay and saved with **Kaydet**, **When** the overlay closes, **Then** the header speaker icon updates within 1 second to match the saved state (and vice versa when opening the overlay after tapping the header icon).
5. **Given** the FRESH alert is currently repeating, **When** sound alerts are turned off, **Then** the buzzer silences immediately while the screen stays consistent.

---

### User Story 4 - Suppress unintended alerts on boot, resume, and skipped states (Priority: P2)

The device never beeps unexpectedly when powered on or when resuming an in-progress brew after a power cut. If someone edits the brew intervals while a brew is running and skips across several stages at once, only the newly entered final stage's alert plays.

**Why this priority**: Prevents noisy false alarms after power flickers or while adjusting intervals mid-brew (FR-32, AC-34).

**Independent Test**: Reboot the device (no beep); start a brew in BREWING, shorten intervals so the brew jumps directly from BREWING to PERFECT (skipping FRESH) and verify only 2 short beeps play with no FRESH toast; shorten again to jump directly to SPOILED and verify only 1 long beep plays; lengthen thresholds backward to BREWING and verify no beep plays.

**Acceptance Scenarios**:

1. **Given** the device powers on or reboots (with sound enabled), **When** the screen finishes starting up, **Then** no beep plays and no toast appears (FR-32, AC-34).
2. **Given** a brew is resumed after a power cut (wired when internet clock sync lands in slice 07), **When** the resumed state is applied, **Then** no alert sound or toast plays for the resumed state (FR-32, AC-34).
3. **Given** a brew is running in BREWING, **When** the user lowers thresholds in settings so elapsed time jumps directly to PERFECT (skipping FRESH), **Then** ONLY PERFECT's 2 short beeps play and NO FRESH toast or FRESH repeat starts (FR-32, AC-34).
4. **Given** a brew is running in BREWING, **When** the user lowers thresholds so elapsed time jumps directly to SPOILED, **Then** ONLY SPOILED's 1 long beep plays (FR-32, AC-34).
5. **Given** a brew is running in FRESH (with or without the toast visible), **When** the user raises `Taze` above elapsed time so the brew returns to BREWING, **Then** no beep plays and any active FRESH alert/toast is dismissed cleanly.

---

### User Story 5 - Work cleanly without a buzzer and provide an overlay Test button (Priority: P2)

If no external buzzer is attached, the tea timer works without errors or degraded behaviour. Inside the settings overlay, a **Test** button next to **"Sesli uyarı"** plays the 3-short-beep pattern once so anyone connecting a buzzer can verify wiring and volume immediately.

**Why this priority**: Devices may be deployed or tested before a buzzer module is wired, and technicians need a 1-tap wiring check on the device (FR-33, AC-35 device part, `docs/design/ui-spec.md §5`).

**Independent Test**: Unplug the buzzer, run a brew through FRESH/PERFECT/SPOILED and tap **Test** in the overlay — confirm zero errors, normal toast, and smooth UI; plug in the buzzer, open settings, tap **Test**, and hear 3 short beeps once.

**Acceptance Scenarios**:

1. **Given** no external buzzer is connected, **When** the device boots, runs a brew through all stages, displays the `"Çay hazır!"` toast, and the user taps **Test**, **Then** no errors occur, the UI remains responsive, and every visual feature works normally (FR-33, AC-35).
2. **Given** the settings overlay is opened, **When** the user views the `"Sesli uyarı"` row, **Then** a **"Test"** button (touch target ≥48×48 px) appears next to the on/off switch (`docs/design/ui-spec.md §5`).
3. **Given** a buzzer is connected and the settings overlay is open, **When** the user taps **Test**, **Then** the buzzer plays the FRESH pattern (3 short beeps: 150 ms on / 150 ms off) once without showing the `"Çay hazır!"` toast and without modifying saved settings (even if `"Sesli uyarı"` is currently switched off).

---

### User Story 6 - Optional quiet hours for visual-only alerts (Priority: P3)

An optional quiet-hours schedule (for example `23:00–07:00`, off by default) suppresses buzzer sounds during those hours whenever the device clock is synced, keeping alerts visual-only (`"Çay hazır!"` toast still shown). Before clock sync exists, quiet hours remain inactive so normal alerts work predictably.

**Why this priority**: Prevents late-night noise in shared spaces once SNTP clock sync arrives in slice 07, without blocking core offline alerts (FR-34).

**Independent Test**: Verify quiet-hours matching logic across boundary times (disabled, daytime window, overnight wrap-around window, unsynced clock vs synced clock) and confirm default is off with zero boot writes.

**Acceptance Scenarios**:

1. **Given** factory-default settings, **When** the device boots, **Then** quiet hours are disabled (off) and stage alerts obey the sound on/off switch (FR-34).
2. **Given** quiet hours are configured (e.g. `23:00–07:00`) AND the device clock is NOT synced, **When** the brew enters FRESH/PERFECT/SPOILED, **Then** quiet hours do NOT suppress audio (normal sound on/off applies) (FR-34).
3. **Given** quiet hours are configured AND the device clock IS synced and falls within the quiet window (including overnight wrap-around such as `23:30` or `06:59` for `23:00–07:00`), **When** the brew enters FRESH, **Then** no sound plays, while the `"Çay hazır!"` toast still appears (FR-34).
4. **Given** quiet hours are configured AND the synced clock is outside the quiet window (e.g. `07:00` or `22:59` for `23:00–07:00`), **When** the brew enters FRESH/PERFECT/SPOILED, **Then** audible alerts play normally.

---

### Edge Cases

- **Non-blocking audio playback**: Playing the 800 ms SPOILED beep or repeating 10 s FRESH alerts MUST NEVER freeze touch handling, elapsed-time 1 Hz ticking, or screen rendering (no visible stall > 100 ms — AC-36, NFR-1).
- **Mid-tone interruption**: Dismissing the `"Çay hazır!"` toast or pressing **Sıfırla** in the middle of an active tone MUST silence the buzzer immediately without waiting for the tone or pattern to finish.
- **Advancing past FRESH while the toast is still open**: If the brew transitions from FRESH to PERFECT (or SPOILED) before the user dismisses the `"Çay hazır!"` toast, the toast and FRESH repeat MUST dismiss cleanly and the new stage's one-shot alert MUST play.
- **Toast interaction with settings overlay**: If the brew enters FRESH while the settings overlay is open, the toast appears cleanly on top and touching anywhere dismisses ONLY the toast (stopping the buzzer) without losing the user's unsaved overlay edits underneath.
- **Rapid taps on header mute icon or Test button**: Rapid taps on the mute icon toggle cleanly with no stuck icon/state mismatch; rapid taps on **Test** restart the 3-beep check cleanly without overlapping tones or stalls.
- **No periodic storage writes**: Alert transitions, toast displays/dismissals, and **Test** taps MUST perform 0 writes to persistent storage; only explicit mute toggles (header icon or overlay **Kaydet**) write to storage and emit a log line (NFR-3, AC-29).
- **Quiet-hours boundary values**: Overnight window (`from > to`, e.g. 23:00–07:00) matches `[from, 24:00) ∪ [00:00, to)`; daytime window (`from < to`, e.g. 13:00–14:00) matches `[from, to)`; equal `from == to` or invalid minute (`≥ 1440`) is treated as quiet hours off.
- **Turkish text rendering**: `"Çay hazır!"` (plain text without emoji glyph per `docs/design/ui-spec.md §5a`) and `"Test"` MUST render with zero missing-glyph boxes (AC-8).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: When a running brew transitions forward into **FRESH**, the device MUST play 3 short beeps (150 ms on / 150 ms off), repeated every 10 seconds for at most 1 minute until acknowledged, and MUST show a full-width, 120 px high centred `"Çay hazır!"` toast in the FRESH accent colour (`#F07F3C`, dark text) (`FR-29`, `FR-30`, `AC-31`, `docs/design/ui-spec.md §5a`).
- **FR-002**: While the `"Çay hazır!"` toast is shown, a single touch anywhere on the screen MUST immediately dismiss the toast and silence the buzzer, and MUST consume the touch event so no underlying button or icon is triggered (`FR-30`, `AC-31`).
- **FR-003**: If not touched, the repeating FRESH buzzer and `"Çay hazır!"` toast MUST stop automatically after 1 minute, leaving the main screen in FRESH (`FR-29`, `FR-30`, `AC-31`).
- **FR-004**: When a running brew transitions forward into **PERFECT**, the device MUST play 2 short beeps (150 ms on / 150 ms off) once; when transitioning forward into **SPOILED**, it MUST play 1 long beep (800 ms) once; transitioning into **BREWING** or **OVER_STEEPED** and pressing **Demledim, başlat** MUST produce no sound (`FR-29`, `AC-32`, `Q14`).
- **FR-005**: Pressing **Sıfırla** MUST immediately stop any active buzzer sound and dismiss any active alert toast (`FR-30`).
- **FR-006**: Tapping the header speaker icon (touch target ≥56×56 px) MUST toggle the persisted sound-alert setting on or off and immediately update the header icon between active speaker and muted speaker (in muted colour); changes saved via the settings overlay `"Sesli uyarı"` switch MUST update the header icon within 1 second, and vice versa (`FR-31`, `AC-33`, `D3`, `docs/design/ui-spec.md §5a`).
- **FR-007**: When sound alerts are off, NO stage-transition buzzer sound may play, while the `"Çay hazır!"` visual toast MUST still appear upon entering FRESH (and dismiss on touch or after 1 minute); turning sound off during an active alert MUST silence the buzzer immediately (`FR-31`, `AC-33`).
- **FR-008**: No alert sound or toast MUST trigger on boot, on brew resume after reboot, or on backward state changes; when an interval edit skips forward across multiple states, ONLY the final entered state's alert MUST trigger, and any active FRESH alert/toast MUST clear when leaving FRESH (`FR-32`, `AC-34`).
- **FR-009**: The settings overlay MUST display a **"Test"** button (touch target ≥48×48 px) next to the **"Sesli uyarı"** switch; tapping **Test** MUST play the FRESH 3-short-beep pattern once without showing the toast and without altering saved settings, even when sound is muted or quiet hours are active (`FR-33`, `docs/design/ui-spec.md §5`).
- **FR-010**: The device MUST operate without errors, hangs, or degraded UI when no external buzzer is connected, and MUST support both passive (tone-driven, default) and active (on/off, active-high or active-low) 3.3 V external buzzer modules via build configuration (`FR-33`, `AC-35`, `docs/hardware/hardware.md §2a`).
- **FR-011**: The system MUST support optional persisted quiet hours (enabled flag / start and end minutes after midnight, default off) that suppress stage-transition buzzer sound while keeping the `"Çay hazır!"` toast whenever the device clock is synced and the local time falls inside the configured window (including overnight wrap-around); when the clock is not synced, quiet hours MUST have no effect (`FR-34`).
- **FR-012**: Buzzer pattern playback, 10-second repeats, and 1-minute auto-dismiss MUST be completely non-blocking so the UI and brew timer never stall longer than 100 ms (`NFR-1`, `AC-36`).
- **FR-013**: All user-visible Turkish strings for alerts (`"Çay hazır!"`, `"Test"`) MUST live in the single application string table and render cleanly with zero missing-glyph boxes, using plain text with no emoji font (`FR-2`, `AC-8`, `docs/design/ui-spec.md §5a`).
- **FR-014**: Toggling mute from the header icon MUST write to persistent storage only on explicit user tap and emit a diagnostic log entry; alert transitions, repeats, toast dismissal, and **Test** taps MUST perform 0 persistent storage writes (`NFR-3`, `AC-29`).

### Key Entities

- **Alert pattern**: Named sequence of tone pulses (`on` / `off` durations and tone frequency) plus repeat behaviour — FRESH (3 × 150 ms / 150 ms, repeating every 10 s up to 60 s), PERFECT (2 × 150 ms / 150 ms, once), SPOILED (1 × 800 ms, once).
- **Visual ready toast**: Full-width 120 px centred banner (`"Çay hazır!"`) backed by a full-screen click catcher that dismisses on any touch or after 60 seconds without passing the touch through.
- **Quiet-hours schedule**: Optional persisted time-of-day window (`from_min`, `to_min` in `0..1439`; absent/disabled by default) evaluated purely against local time when the clock is valid.
- **Alert suppression state**: Tracks the previously observed brew state (plus a resume-suppression flag prepared for slice 07) so boot, resume, and multi-stage threshold jumps trigger only the intended final transition alert.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: AC-31, AC-32, AC-33, AC-34, AC-35 (device part), and AC-36 pass on the board (tested both with an external buzzer attached and with no buzzer attached).
- **SC-002**: Entering FRESH starts the 3-beep pattern and displays `"Çay hazır!"` within 1 second; touching anywhere stops both within 250 ms with 0 pass-through activations of underlying controls across 100 % of trials.
- **SC-003**: Unacknowledged FRESH alerts repeat at 10-second intervals (±1 s) and auto-stop (sound and toast) at 60 seconds (±2 s), keeping the screen in FRESH.
- **SC-004**: Toggling mute from the header icon or settings overlay suppresses 100 % of transition sounds while still showing the `"Çay hazır!"` toast, synchronizes both controls within 1 second, and survives 3 consecutive power cycles.
- **SC-005**: Booting, simulated resume, backward threshold edits, and multi-stage forward threshold jumps produce 0 unintended alerts and play only the final entered state's pattern in 100 % of trials.
- **SC-006**: During active buzzer playback (FRESH repeats and 800 ms SPOILED tone), 0 visible UI stalls longer than 100 ms occur, elapsed time ticks cleanly at 1 Hz, and power-on to first frame remains under 2 seconds (`AC-36`, `NFR-1`, `NFR-2`).
- **SC-007**: Quiet-hours window evaluation passes 100 % of unit-tested boundary cases (disabled, daytime window, overnight wrap-around, boundaries `from - 1`, `from`, `to - 1`, `to`, equal start/end, and unsynced clock).

## Assumptions

- **Out of scope for this slice**: Web endpoint `POST /api/buzzer/test` and web editing of sound/quiet hours (slice 08), SNTP clock sync and brew resume after power cut (slice 07 — slice 05 prepares the resume-suppression hook and quiet-hours check, which automatically activate once slice 07 sets the system clock and resume flag), and phone push notifications (`Q15`, out of scope in v1).
- **Default alert selections (`Q14`)**: FRESH repeats until touched (max 1 min); PERFECT and SPOILED play once; **Demledim, başlat** touch click is off.
- **Toast text (`docs/design/ui-spec.md §5a`)**: Uses plain text `"Çay hazır!"` without the teapot emoji because no emoji font is included in the firmware.
- **Test button behaviour**: Pressing **Test** in the settings overlay always plays the 3-short-beep pattern once regardless of mute or quiet-hours state so users can verify physical buzzer wiring even while muted.
- **Buzzer hardware default (`docs/hardware/hardware.md §2a`)**: Defaults to a 3.3 V passive piezo buzzer module (~2.7 kHz tone) on the Sensor AD header, with build-time options for active (plain on/off) and active-low modules. Because hardware presence cannot be electrically sensed, silent operation when unplugged is expected and non-erroneous (`FR-33`).
- **Overlay layout fit**: Placing the **Test** button (minimum 48×48 px touch target) next to the `"Sesli uyarı"` switch fits cleanly inside the existing `520×360` overlay card's `48 px` sound row (`478 px` wide).
