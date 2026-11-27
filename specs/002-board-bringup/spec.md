# Feature Specification: Board Bring-up and Project Skeleton (Slice 01)

**Feature Branch**: `002-board-bringup`

**Created**: 2026-11-27

**Status**: Draft

**Input**: User description: "docs/slices/01-board-bringup.md" — the slice's `/speckit-specify` prompt: device bring-up for the Tea Timer firmware on the Waveshare ESP32-S3-Touch-LCD-4.3 (800×480 touch screen); milestone M1 in `docs/design/technical-spec.md §10`.

## Context

Every later slice (main screen, settings, sound, Wi-Fi, clock, web page) needs a screen that draws reliably and touch input that works. The legacy firmware ran on this exact board, but it lived inside a modified copy of the graphics library, declared only half of the 16 MB flash, left the native USB port switched to CAN mode, and could not be built on another machine (legacy bugs B11–B14 in `docs/legacy/legacy-analysis.md §5`). Its display, touch and backlight code is known to work on the device and is kept as a port source in `docs/legacy/board_bringup/`.

This slice delivers a clean, portable firmware foundation and nothing tea-specific.

**Primary user**: a developer who builds and flashes the board.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Screen comes up clean after flashing (Priority: P1)

A developer flashes the firmware and powers the board. Within 2 seconds the backlight is on and the screen shows a plain placeholder: the text "Tea Timer" and the firmware version. The picture is stable: no flicker, tearing, shifting or noise.

**Why this priority**: Nothing else in the product can be built or checked without a working display.

**Independent Test**: Flash, power-cycle, time from power-on to the first visible frame with the device log and a stopwatch; observe the screen for 5 minutes.

**Acceptance Scenarios**:

1. **Given** a freshly flashed board, **When** it is powered on, **Then** the placeholder screen with "Tea Timer" and the firmware version appears within 2 s (AC-28).
2. **Given** the placeholder screen, **When** it is watched for 5 minutes, **Then** there is no flicker, tearing, image drift or corruption.
3. **Given** the board is reset with the reset button, **When** it restarts, **Then** the same screen appears again within 2 s.

---

### User Story 2 - Touch works across the whole screen (Priority: P1)

The developer touches and drags on the screen; a diagnostic readout on the placeholder screen shows the current touch coordinates, proving that touch works over the full 800×480 area and that coordinates match the finger position.

**Why this priority**: Every later interaction (start, reset, settings, Wi-Fi) depends on accurate touch.

**Independent Test**: Touch each corner and the centre; read the coordinates shown.

**Acceptance Scenarios**:

1. **Given** the placeholder screen, **When** the developer touches near each of the four corners, **Then** the readout shows coordinates within 20 px of (0,0), (799,0), (0,479), (799,479) respectively.
2. **Given** a finger dragged across the screen, **When** it moves, **Then** the readout follows continuously and the drawing shows no tearing while it updates.
3. **Given** no touch, **When** the screen is left alone, **Then** the readout shows the last released position or an idle indication, never phantom touches.

---

### User Story 3 - Backlight can be switched by firmware (Priority: P2)

The backlight is on after boot, and firmware can turn it off and on again. A temporary diagnostic control on the placeholder screen exercises this.

**Why this priority**: Needed later for screen-off on idle (`docs/product/decisions.md` Q9) and for diagnosing a "blank screen" fault; not needed for the main flow.

**Independent Test**: Use the diagnostic control to switch the backlight off, then on.

**Acceptance Scenarios**:

1. **Given** the board just booted, **When** the screen is checked, **Then** the backlight is on.
2. **Given** the diagnostic control, **When** it is used, **Then** the backlight turns off and, after a few seconds or a touch, turns back on, with the screen content intact.

---

### User Story 4 - Both USB-C ports usable (Priority: P2)

The developer flashes and reads logs through the USB-C port marked UART, and a PC also detects the device on the native USB-C port (USB mode, not CAN mode) while the firmware runs.

**Why this priority**: The legacy firmware disabled the native port (B14), which confused flashing and debugging.

**Independent Test**: Flash and monitor over the UART port; plug a PC into the native port and check that a device appears.

**Acceptance Scenarios**:

1. **Given** the UART port connected, **When** the developer flashes and opens the monitor, **Then** flashing succeeds with automatic reset and boot logs appear.
2. **Given** the firmware running, **When** a PC is connected to the native USB-C port, **Then** the PC detects a USB device.

---

### User Story 5 - Portable, clean build with full flash (Priority: P1)

Another developer clones the repository on a different machine with only the standard toolchain installed and builds it without edits. The build uses the unmodified third-party graphics library from the public registry, compiles no demo code, and produces firmware that uses the full 16 MB of flash with a layout reserving space for two firmware images and settings storage.

**Why this priority**: Every later slice builds on this project setup; a non-portable or wrongly sized setup would have to be redone.

**Independent Test**: Fresh clone in a new folder on a second machine (or clean directory), build, flash; inspect the dependency lock file and the partition layout printed at boot.

**Acceptance Scenarios**:

1. **Given** a fresh clone, **When** the documented build command is run, **Then** it completes with zero warnings in project code and no manual steps beyond installing the toolchain.
2. **Given** the committed dependency lock file, **When** inspected, **Then** it contains no absolute local paths and pins the third-party libraries to registry versions (AC-30).
3. **Given** the built firmware, **When** the build contents are inspected, **Then** no graphics-library demo code is included and the library sources are unmodified (AC-30).
4. **Given** the device boots, **When** the boot log is read, **Then** it reports 16 MB of flash and a partition table with two application slots, OTA data, and settings storage.

### Edge Cases

- Power applied without a host (USB power bank): the screen must still come up within 2 s.
- Board reset while the screen is drawing: no stuck blank screen after restart (if a blank screen ever appears after flashing, a reset must recover it, per the board vendor FAQ).
- A different board variant (4.3B / 4.3C) has a different pinout: out of scope; documented as a precondition.
- Touch controller not answering at boot (e.g. loose connection): the screen still comes up, and the log reports the touch failure clearly instead of hanging.
- Native USB port connected while flashing over the UART port: both work; flashing is not disturbed.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The device MUST show a placeholder screen with "Tea Timer" and the firmware version within 2 s of power-on (AC-28, NFR-2).
- **FR-002**: The display MUST be free of visible tearing, flicker and drift during static display and during touch-driven updates.
- **FR-003**: Touch input MUST be detected over the full 800×480 area, with reported coordinates within 20 px of the touched point.
- **FR-004**: The placeholder screen MUST include a temporary touch-coordinate readout and a temporary backlight off/on control; both are marked for removal in slice 03.
- **FR-005**: The backlight MUST be on after boot and MUST be switchable off and on by firmware.
- **FR-006**: After start-up the board MUST be in USB mode on the native port (not CAN mode), with the touch controller and the panel out of reset and the memory-card slot deselected.
- **FR-007**: Flashing and logging MUST work through the UART USB-C port with automatic reset.
- **FR-008**: The project MUST build from a clean checkout with only the standard toolchain, using third-party libraries from the public registry, unmodified, pinned in a committed lock file without absolute paths (AC-30, legacy bug B11).
- **FR-009**: No graphics-library demo code may be compiled into the firmware (AC-30).
- **FR-010**: The firmware MUST declare the module's full 16 MB of flash (legacy bug B13) and use a partition layout with two application slots, OTA data and settings storage, as defined in `docs/design/technical-spec.md §8`.
- **FR-011**: Project code MUST build with zero compiler warnings at the project's strict warning level (NFR-4, constitution VI); each source file defines its own log tag (legacy bug B12).
- **FR-012**: The board's IO-expander outputs (backlight, resets, USB/CAN select, card select) MUST be controlled by named, individual settings rather than fixed byte values (legacy bug B14, constitution IV).
- **FR-013**: The board-support code MUST be derived from the known-good legacy bring-up code in `docs/legacy/board_bringup/`, not rewritten from scratch (constitution IV).
- **FR-014**: The device log MUST report the time from boot to first frame, the detected flash size, and any display/touch initialisation failure.

### Key Entities

- **Board state**: the set of named board outputs (backlight on/off, panel reset, touch reset, card select, USB/CAN select) and their current values.
- **Firmware identity**: project name and version shown on the placeholder screen and in the log.
- **Partition layout**: settings storage, OTA data, two application slots, spare data storage.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: First frame appears in under 2 s from power-on in 10 out of 10 power cycles.
- **SC-002**: Zero visible tearing, flicker or drift events during a 5-minute observation including 1 minute of continuous dragging.
- **SC-003**: Touches at the 4 corners and the centre are reported within 20 px of the target in 5 out of 5 points.
- **SC-004**: A second developer builds and flashes from a fresh clone in under 15 minutes (toolchain already installed), with zero edits and zero warnings in project code.
- **SC-005**: The boot log reports 16 MB of flash, and a PC detects the device on the native USB-C port in 3 out of 3 attempts.
- **SC-006**: The lock file contains 0 absolute paths, and the build includes 0 demo modules.

## Assumptions

- The physical board is the Waveshare ESP32-S3-Touch-LCD-4.3, SKU 25948, module N16R8 — not the 4.3B/4.3C variants (`docs/product/decisions.md` Q11).
- Display timings, pin map and IO-expander bits are those in `docs/hardware/hardware.md`, proven by the legacy firmware; no new hardware characterisation is needed.
- Flash and PSRAM run at the proven, non-experimental speed (`docs/hardware/hardware.md §6` project decision); the higher-speed option is considered only if drift appears with Wi-Fi in slice 06.
- Display drift caused by Wi-Fi traffic is out of scope here (no Wi-Fi yet) and is verified in slice 06 (AC-19).
- "Firmware version" is the project version string set in the build; a placeholder such as 0.1.0 is acceptable for this slice.
- The diagnostic readout and backlight control are developer aids, not product features, and are removed when the main screen arrives (slice 03).
- Toolchain: the framework and version fixed by the constitution (Technology Constraints); installing it is a documented precondition, not part of this slice.
- Out of scope: any tea-timer UI, settings, Wi-Fi, sound, clock.
