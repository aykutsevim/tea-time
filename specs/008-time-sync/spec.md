# Feature Specification: Internet Time Sync, Turkish Clock & Brew Resume (Slice 07)

**Feature Branch**: `008-time-sync`

**Created**: 2026-11-28

**Status**: Draft

**Input**: User description: "Slice 07 (time-sync — see docs/slices/07-time-sync.md)" — current local date and time synchronized from the internet, Turkish date/clock display in the header, real clock times in the stage list, persisted time zone, power-cut brew resume without spurious alert sounds, and activation of quiet hours; milestone M6 in `docs/design/technical-spec.md §10`.

## Context

The Waveshare ESP32-S3-Touch-LCD-4.3 board has no battery-backed real-time clock (`docs/product/decisions.md` Q13). Without internet time synchronization, the screen cannot show the current date and time, the stage list cannot display the actual clock time each tea stage begins, and any power cut wipes out a running brew (fixing legacy bug B2).

Slice 06 connected the device to the office Wi-Fi network, and Slices 03–05 prepared the unsynced clock placeholders in the header, the `"—"` stage clock-time column, the quiet-hours check, and the resume-suppression alert hook. This slice brings live internet time to the device, renders the Turkish date and 24-hour clock in the header, populates real stage clock times, persists synced brews across power cuts, and activates quiet hours automatically once the clock is valid.

**Users**: office staff glancing at the tea timer for the current time and when each tea stage will be ready, and anyone whose active brew must survive an office power flicker or unplugged cable.

**Sources**:
- Brew persistence/resume, Turkish date/time, SNTP sync, time zone, unsynced placeholder, alert suppression, and quiet hours: `docs/product/functional-spec.md` §4 (FR-14), §5 (FR-15–FR-18), §7a (FR-32, FR-34), §8 (NFR-1–NFR-3).
- Acceptance criteria: `docs/product/acceptance-criteria.md` (AC-8, AC-20, AC-22, AC-23, AC-28, AC-29; web TZ form for AC-21 completes in slice 08).
- Header clock/date layout & stage list clock times: `docs/design/ui-spec.md` §1.2, §2, §3.3.
- Decisions: `docs/product/decisions.md` (D8, D11, Q13).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Unsynced clock placeholders and offline brew independence (Priority: P1)

Before the device receives valid time from the internet (e.g., at boot before Wi-Fi connects, or when operating without internet), the header clearly shows `"Saat senkronize edilmedi"`, `"--"` for the date, and `"--:--"` for the clock, while tea brewing continues to work completely normally.

**Why this priority**: People must never see a bogus date like `1970` or be blocked from brewing tea when the internet is down (FR-18, D11, AC-20).

**Independent Test**: Boot the device with no internet connection; confirm the header displays `"Saat senkronize edilmedi"`, `"--"`, and `"--:--"`, stage clock times show `"—"`, and starting/resetting a brew works normally with zero stalls.

**Acceptance Scenarios**:

1. **Given** the device has just booted and has not yet synchronized with an internet time server, **When** the user views the header, **Then** the weekday line displays `"Saat senkronize edilmedi"`, the date line displays `"--"`, and the clock displays `"--:--"` (FR-18, D11, AC-20).
2. **Given** the clock is not synchronized, **When** the user starts, watches, and resets a brew, **Then** the brew timer, elapsed counter, ring progress, stage list offsets, and alerts operate normally without delay or error (FR-18, FR-25).

---

### User Story 2 - Automatic internet time sync and Turkish date/time display (Priority: P1)

Within 30 seconds of gaining a network IP address on an internet-connected Wi-Fi network, the device synchronizes its clock automatically (using `pool.ntp.org` with `time.google.com` as fallback, resyncing approximately hourly) and displays the local Turkish weekday, date, and 24-hour clock (hours, minutes, and small seconds) updated every second.

**Why this priority**: Displaying accurate local Turkish date and time is a core visible feature of the main screen and enables brew persistence and stage clock times (FR-15, FR-16, AC-20).

**Independent Test**: Connect the device to a Wi-Fi network with internet access, measure time from IP assignment to valid header clock (`≤ 30 s`), verify local Turkish weekday and date (e.g. `"Cuma"`, `"27 Kasım 2026"`), verify 24-hour clock ticks cleanly every second with small `:SS`, and confirm all Turkish weekday/month glyphs render without missing-glyph boxes.

**Acceptance Scenarios**:

1. **Given** the device connects to Wi-Fi and obtains a network address with internet access, **When** up to 30 seconds elapse, **Then** the device synchronizes time from `pool.ntp.org` (falling back to `time.google.com` if needed) and updates the header to show the correct local Turkish weekday (e.g., `"Cuma"`), Turkish date (e.g., `"27 Kasım 2026"`), and 24-hour clock (`HH:MM` with small `:SS`) (FR-15, FR-16, D11, AC-20).
2. **Given** the clock is synchronized, **When** time advances second by second and crosses minute, hour, and midnight boundaries, **Then** the clock updates smoothly every second without visible flicker or UI stalls, and the date and weekday update accurately at `00:00:00` (FR-15, NFR-1).
3. **Given** the device remains connected for more than an hour, **When** the periodic hourly resync runs in the background, **Then** the clock stays accurate with 0 persistent storage writes and no visible UI freeze (FR-16, NFR-1, NFR-3, AC-29).

---

### User Story 3 - Persisted time zone setting with immediate display update (Priority: P1)

The device stores a configurable time zone (POSIX time-zone format), defaulting to Istanbul (`UTC+3`, no DST: `<+03>-3`). Changing the stored time zone immediately updates the displayed local date, weekday, clock, and stage clock times, and persists across reboots (the web UI form for users to edit it is delivered in Slice 08).

**Why this priority**: Users in Istanbul get the right local time out of the box with zero configuration, while offices in other regions can change the time zone cleanly once Slice 08 exposes it on the web page (FR-17).

**Independent Test**: Verify factory-default time zone produces Istanbul (`UTC+3`) local time with zero boot writes; change the stored time zone (e.g., to UTC or Berlin) and verify the displayed header clock/date and stage clock times update within 1 second and survive a reboot.

**Acceptance Scenarios**:

1. **Given** factory-default settings (no saved time zone), **When** the clock synchronizes, **Then** the device displays local Istanbul time (`UTC+3`, no DST) with 0 persistent storage writes at boot (FR-17, AC-29).
2. **Given** the clock is synchronized, **When** the time zone setting is updated to a different valid POSIX time zone (e.g., `UTC0` or `CET-1CEST,M3.5.0,M10.5.0/3`), **Then** the header date, weekday, clock, and stage clock times update within 1 second to the new local time, the write is logged once, and the setting survives power cycles (FR-17, NFR-3).
3. **Given** an empty or overlong (`> 64` characters) time-zone value is supplied, **When** saving is attempted, **Then** the update is rejected without modifying the active or stored time zone.

---

### User Story 4 - Synced brew survives a power cut and resumes silently (Priority: P1)

When a user starts a brew while the clock is synchronized, the device records the brew's start timestamp once in persistent storage. If power is lost and later restored, as soon as the clock synchronizes again the brew automatically resumes with `elapsed = now − start` (including downtime) and displays the correct current brew stage—without playing false transition beeps or toasts. Pressing **Sıfırla** clears the remembered brew so subsequent reboots start idle.

**Why this priority**: Fixes legacy bug B2 and ensures office staff do not lose track of how old the tea in the pot is after a brief power cut or accidental unplugging (FR-14, FR-32, AC-22).

**Independent Test**: With synced clock, start a brew, wait 5 minutes, unplug power for 2 minutes, plug power back in, verify that once the clock syncs the brew resumes at `≈ 7` minutes elapsed in the matching brew stage with NO beep and NO `"Çay hazır!"` toast; then tap **Sıfırla**, reboot, and verify the screen stays IDLE.

**Acceptance Scenarios**:

1. **Given** the clock is synchronized, **When** the user taps **Demledim, başlat**, **Then** the device saves the brew start timestamp once to persistent storage (emitting a diagnostic log entry) and starts counting normally (FR-14, NFR-3, AC-29).
2. **Given** a synced brew was started and power is removed for several minutes, **When** power returns and the device reconnects and synchronizes its clock, **Then** the brew automatically resumes with `elapsed = now − start` (reflecting both pre-outage brewing time and downtime), transitions directly to the matching brew stage, and plays NO transition sound or `"Çay hazır!"` toast on resume (FR-14, FR-32, AC-22, AC-34).
3. **Given** a synced brew is running (or was resumed after a power cut), **When** the user taps **Sıfırla**, **Then** the stored start timestamp is erased from persistent storage (logged) and a subsequent power cycle boots cleanly to IDLE (FR-14, AC-22).
4. **Given** a stored start timestamp is older than 7 days or lies in the future relative to the newly synced clock, **When** the clock synchronizes after boot, **Then** the invalid timestamp is discarded and cleared, and the device remains cleanly in IDLE (FR-14).

---

### User Story 5 - Unsynced brew does not persist or break across reboots (Priority: P1)

If a user starts a brew before the clock has synchronized, the brew runs purely on the device's internal monotonic timer with zero persistent storage writes. After a power cut or reboot, that unsynced brew is not resumed and the device boots cleanly to IDLE with no errors.

**Why this priority**: Guarantees predictable behaviour without a hardware RTC and ensures zero flash writes or corrupt resume math when starting offline (FR-14, AC-23, NFR-3).

**Independent Test**: Boot offline (clock unsynced), start a brew (confirm 0 persistent storage writes in log), reboot the board, and confirm the screen boots cleanly to IDLE with no errors or unexpected resume once the clock later syncs.

**Acceptance Scenarios**:

1. **Given** the clock is NOT synchronized, **When** the user taps **Demledim, başlat**, **Then** the brew runs normally on the monotonic timer and performs 0 persistent storage writes (FR-14, NFR-3, AC-23, AC-29).
2. **Given** an unsynced brew was running, **When** the device is power-cycled (even if internet time later syncs after reboot), **Then** the previous unsynced brew is NOT resumed and the device remains cleanly in IDLE (FR-14, AC-23).

---

### User Story 6 - Real clock times in the stage list (Priority: P2)

Once the clock is synchronized and a brew is running, each of the 5 rows in the main screen's stage list displays the actual local 24-hour clock time (`HH:MM`) when that stage begins (for example `14:05`, `14:30`, `14:45`, `16:05`, `17:05`). While idle or while the clock is unsynced, the stage time column displays `"—"`.

**Why this priority**: Lets office staff glance at the screen and immediately know "tea will be fresh at 14:30" without doing mental arithmetic on `+25 dk` (decision D8, `docs/design/ui-spec.md §1.2`).

**Independent Test**: Before clock sync, verify all 5 stage list time slots display `"—"`; after clock sync while idle, verify `"—"`; start a brew and verify all 5 rows show `start + threshold` in `HH:MM`; edit thresholds in settings overlay and verify stage clock times recompute immediately; press **Sıfırla** and verify they return to `"—"`.

**Acceptance Scenarios**:

1. **Given** the clock is not synchronized (idle or brewing), **When** viewing the 5-row stage list, **Then** every row shows `"—"` in the right-hand clock-time column (D8, `docs/design/ui-spec.md §1.2`).
2. **Given** the clock is synchronized and a brew is running, **When** viewing the 5-row stage list, **Then** row 0 shows the brew start time (`HH:MM`) and rows 1–4 show `start + t_fresh`, `start + t_perfect`, `start + t_over`, and `start + t_spoiled` formatted as local 24-hour `HH:MM` (D8).
3. **Given** a synced brew is running and the user edits brew intervals in settings or changes the time zone, **When** the change is applied, **Then** the stage clock times update within 1 second to match the new thresholds or time zone without restarting the brew (FR-7, FR-17, D8).
4. **Given** the brew is reset (**Sıfırla**), **When** returning to IDLE, **Then** all 5 stage clock-time slots return to `"—"`.

---

### User Story 7 - Quiet hours activate automatically once the clock is synced (Priority: P3)

The optional quiet-hours schedule prepared in Slice 05 (off by default) automatically takes effect once the clock is valid: stage-transition buzzer sounds are suppressed during the configured local-time window while visual `"Çay hazır!"` toasts still appear.

**Why this priority**: Completes FR-34 end-to-end now that real local time exists on the device, with no extra configuration burden since quiet hours remain off by default (FR-34).

**Independent Test**: With quiet hours configured to include the current synced local minute, enter FRESH and verify the `"Çay hazır!"` toast appears while no sound plays; outside the quiet window (or with quiet hours disabled), alerts behave normally.

**Acceptance Scenarios**:

1. **Given** quiet hours are disabled (default) and the clock is synchronized, **When** a brew enters FRESH, PERFECT, or SPOILED, **Then** audible alerts obey the normal sound on/off switch (FR-34).
2. **Given** quiet hours are enabled for a window covering the current synced local time, **When** a brew enters FRESH, **Then** no buzzer sound plays while the `"Çay hazır!"` visual toast still appears (FR-34).

---

### Edge Cases

- **Manual brew started before post-power-cut clock sync completes**: If a saved `brew_start` exists in storage from before a power cut, and the user taps **Demledim, başlat** manually *before* internet time syncs, the user's new active brew MUST take precedence—when the clock subsequently syncs, it MUST NOT overwrite or jump the running brew (and should discard the stale pre-reboot saved start cleanly).
- **Clock syncs while an unsynced brew is already running**: Elapsed time MUST remain continuous (no backward or forward jump) because elapsed time uses the monotonic clock; the header clock switches from `--:--` to live local time, the stage list computes live `HH:MM` times from `now − elapsed`, and NO storage write occurs (so the unsynced brew still does not resume after a reboot per FR-14).
- **Resumed brew already past SPOILED**: If a power cut lasts longer than `t_spoiled` (but within 7 days), resuming enters SPOILED directly, displays the true elapsed time (capped at `99:59:59` per FR-12), keeps counting, and plays NO SPOILED beep (FR-32).
- **Stored start timestamp slightly in the future or older than 7 days**: Any saved start where `now < start` or `now − start > 7 days` (`604 800 s`) MUST be discarded and cleared from storage cleanly, keeping the device in IDLE.
- **Unreachable NTP servers / captive or offline LAN**: If Wi-Fi connects to a router without internet access, time sync MUST fail silently without stalling the UI, Wi-Fi, or brew timer, leaving the header in the unsynced placeholder state (`FR-25`, `NFR-1`).
- **Midnight / month / year / DST transitions**: Local weekday, date, clock, and stage list times wrapping past `23:59` (e.g., brew started at `23:45` with `+25 dk` → `00:10`) MUST format cleanly in local time.
- **All Turkish date glyphs**: All 7 Turkish weekday names (`Pazar`, `Pazartesi`, `Salı`, `Çarşamba`, `Perşembe`, `Cuma`, `Cumartesi`) and all 12 Turkish month names (`Ocak`, `Şubat`, `Mart`, `Nisan`, `Mayıs`, `Haziran`, `Temmuz`, `Ağustos`, `Eylül`, `Ekim`, `Kasım`, `Aralık`) MUST render with zero missing-glyph boxes (`AC-8`).
- **Zero periodic storage writes**: Hourly resyncs, 1 Hz screen updates, and running/idle states perform 0 persistent storage writes; writes happen ONLY on synced Start, Reset (clearing a stored start), stale-timestamp discard on resume, or explicit TZ update (`NFR-3`, `AC-29`).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Before internet time has been synchronized, the header MUST display `"Saat senkronize edilmedi"` on the weekday line, `"--"` on the date line, and `"--:--"` in the clock area, while allowing full offline brew timer operation (`FR-18`, `D11`, `AC-20`).
- **FR-002**: Upon obtaining a Wi-Fi IP address, the device MUST synchronize wall-clock time automatically using `pool.ntp.org` with `time.google.com` as fallback and resynchronize approximately every hour without blocking the UI or brew timer (`FR-16`, `FR-25`, `AC-20`).
- **FR-003**: Once synchronized, the header MUST display the current local Turkish weekday name, Turkish date (`D Month YYYY`, e.g. `27 Kasım 2026`), and 24-hour clock (`HH:MM` with small `:SS`), updated every second with zero missing Turkish glyphs and updating screen widgets only when displayed text changes (`FR-15`, `D11`, `AC-8`, `AC-20`, `NFR-1`).
- **FR-004**: The device MUST persist a configurable POSIX time-zone string (max 64 bytes) defaulting to `<+03>-3` (Istanbul, UTC+3, no DST) with 0 boot writes; updating the time zone MUST apply immediately (updating header date/time and stage clock times within 1 second), persist across reboots, and reject invalid/empty/overlong strings (`FR-17`, `NFR-3`, `AC-29`).
- **FR-005**: When **Demledim, başlat** is pressed while the clock is valid, the device MUST persist the brew start timestamp (Unix epoch) once to storage and emit a diagnostic log entry; when pressed while the clock is not valid, it MUST write nothing to storage (`FR-14`, `NFR-3`, `AC-22`, `AC-23`, `AC-29`).
- **FR-006**: When **Sıfırla** is pressed, the device MUST erase any persisted brew start timestamp (emitting a diagnostic log entry when erasing) so subsequent boots start IDLE (`FR-14`, `AC-22`).
- **FR-007**: On boot (or upon the first valid clock sync after boot), if a persisted brew start timestamp exists and no brew is already running, the device MUST resume the brew with `elapsed = now − start` whenever `0 <= elapsed <= 7 days` (`604 800 s`), suppressing any stage-transition alert sound or `"Çay hazır!"` toast for the resumed state; if `now < start` or `elapsed > 7 days`, it MUST discard and erase the stale timestamp and remain IDLE (`FR-14`, `FR-32`, `AC-22`, `AC-34`).
- **FR-008**: If a brew was started before clock sync, subsequent clock sync MUST NOT interrupt, reset, or overwrite the running brew, and an unsynced brew MUST NOT resume after reboot (`FR-14`, `AC-23`).
- **FR-009**: While a brew is running and the clock is valid, each of the 5 stage list rows MUST display the local 24-hour `HH:MM` clock time when that stage starts (`brew_start + stage_threshold`), recomputing within 1 second on threshold or time-zone changes; while idle or before clock sync, every stage clock-time slot MUST display `"—"` (`D8`, `docs/design/ui-spec.md §1.2`).
- **FR-010**: Once the clock is valid, optional quiet hours (`FR-34`) MUST suppress stage-transition buzzer sounds during the configured local-time window while keeping the `"Çay hazır!"` visual toast active (`FR-34`).
- **FR-011**: The existing status endpoint (`GET /api/status`) MUST reflect the live `time_synced` boolean and ISO-8601 local timestamp (`now`) once the clock is valid (`docs/design/technical-spec.md §4.5`).
- **FR-012**: All Turkish weekday and month names MUST live in the single application string table (zero locale dependency) and boot-to-first-frame MUST remain under 2 seconds (`FR-2`, `NFR-2`, `AC-8`, `AC-28`).

### Key Entities

- **Clock Sync State**: Whether wall-clock time is valid (synchronized to a real modern calendar date), current local date/time broken down into year/month/day/weekday/hour/minute/second, and active POSIX time-zone string.
- **Time-Zone Setting**: Persisted POSIX TZ string (`≤ 64` chars, default `"<+03>-3"`), applied at boot and immediately upon change.
- **Persisted Brew Start**: Optional stored Unix epoch timestamp written once on synced Start, cleared on Reset or invalid/expired discard, used to resume an interrupted brew across power cuts.
- **Stage Clock Schedule**: Five derived local `HH:MM` timestamps (`start + 0`, `start + t_fresh`, `start + t_perfect`, `start + t_over`, `start + t_spoiled`) displayed in the stage list when brewing with a valid clock, or `"—"` otherwise.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: Acceptance criteria `AC-20`, `AC-22`, `AC-23`, `AC-8` (all Turkish weekday/month glyphs), `AC-28` (`< 2 s` boot to first frame), and `AC-29` (zero periodic storage writes) all pass on the physical device.
- **SC-002**: After connecting to an internet-enabled Wi-Fi network, the header transitions from `"--:--"` / `"Saat senkronize edilmedi"` to accurate local Turkish date and 24-hour time within 30 seconds (`AC-20`).
- **SC-003**: Starting a synced brew, waiting 5 minutes, removing power for 2 minutes, and restoring power resumes the brew automatically once time syncs at `≈ 7` minutes elapsed (±5 s) in the right brew stage with 0 false alert sounds/toasts; pressing **Sıfırla** and rebooting starts cleanly in IDLE (`AC-22`).
- **SC-004**: Starting a brew while unsynced performs 0 persistent storage writes, runs normally, and boots cleanly to IDLE after a power cycle (`AC-23`).
- **SC-005**: Updating the persisted time zone updates header date/time and stage clock times within 1 second and survives reboot (`FR-17`).
- **SC-006**: All 5 stage list rows display accurate local `HH:MM` start times while brewing with a valid clock, recompute within 1 second on threshold changes, and show `"—"` when idle or unsynced (`D8`).
- **SC-007**: Time synchronization, 1 Hz clock ticking, and brew resume introduce 0 UI stalls longer than 100 ms (`NFR-1`) and 100 % of brew-resume arithmetic boundary cases pass host unit tests (`AC-26`).

## Assumptions

- **Out of scope for this slice**: The web UI form and `/api/config` endpoint for users to edit the time zone or quiet hours from a browser (delivered in Slice 08 — this slice implements the full device-side TZ persistence, immediate apply, and event notification, tested via a temporary debug/verification path or settings call until Slice 08 exposes `/api/config`), and external hardware RTC modules (`Q13`: out of scope for v1).
- **Clock validity threshold**: Wall-clock time is considered valid once it is beyond a sane modern epoch (`> 2023-11-14 UTC`), distinguishing real SNTP time from the device's default `1970` boot clock.
- **7-day brew resume horizon**: Any persisted brew start older than 7 days (`604 800 s`) or in the future relative to synced time is treated as stale/invalid and discarded cleanly rather than resuming an ancient tea pot (`docs/design/technical-spec.md §4.2`).
- **Clock display format**: Per `docs/slices/07-time-sync.md` and `docs/design/ui-spec.md §1.2`, the header clock shows 24-hour `HH:MM` prominently with small `:SS` beside it, updated at 1 Hz only when the second changes; weekday appears on the top left header line and `D Month YYYY` (Turkish month name) on the second left header line.
- **Turkish calendar strings**: Weekday and month names are looked up from the firmware's central Turkish string table rather than relying on C library locale support.
