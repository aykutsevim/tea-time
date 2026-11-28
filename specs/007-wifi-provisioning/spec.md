# Feature Specification: Wi-Fi Provisioning & Main-Screen Status (Slice 06)

**Feature Branch**: `007-wifi-provisioning`

**Created**: 2026-11-28

**Status**: Draft

**Input**: User description: "Slice 06 (wifi-provisioning — see docs/slices/06-wifi-provisioning.md)" — Wi-Fi setup through a device hotspot with a captive portal, automatic reconnection with fallback hotspot, header Wi-Fi status indicator with tap info and 3-second forget confirmation, and non-blocking operation without display drift; milestone M5 in `docs/design/technical-spec.md §10`.

## Context

The tea timer needs to join the office Wi-Fi network so future slices can synchronize internet time (slice 07) and serve the local web settings page (slice 08). Because the touchscreen device has no on-screen keyboard, users configure Wi-Fi from a smartphone by joining a temporary hotspot hosted by the device—the same setup flow used by everyday smart devices.

Slice 03 placed the header Wi-Fi icon as an inert placeholder, and slices 04–05 completed settings persistence, the on-device settings overlay, and sound/visual alerts. This slice brings the device onto the local Wi-Fi network cleanly, keeps the user informed of connection status directly on the main screen, lets users change or forget the network on demand, and guarantees that network activity never disrupts tea brewing or display quality.

**Users**: office staff setting up the tea timer for the first time from an Android or iOS phone, anyone checking the device's network address or status on the screen, and anyone moving the device to a different Wi-Fi network.

**Sources**:
- Wi-Fi provisioning, reconnection, forget, status icon, and non-blocking guarantees: `docs/product/functional-spec.md` §6 (FR-19–FR-25), §8 (NFR-1–NFR-3).
- Acceptance criteria: `docs/product/acceptance-criteria.md` (AC-8, AC-13–AC-19, AC-28, AC-29).
- Visual header icon states, tap toast, provisioning banner, and forget dialog styling: `docs/design/ui-spec.md` §1.2, §2, §3.2, §6, §7.
- Decisions: `docs/product/decisions.md` (Q2, Q3, Q5, D3).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - First-boot hotspot and on-screen setup banner (Priority: P1)

When the tea timer powers on with no saved Wi-Fi network, it automatically opens a password-protected hotspot named `TeaTimer-XXXX` (using the last 4 hexadecimal characters of the device's unique network address) and shows a clear Turkish setup banner on the main screen with the hotspot name and its 8-character password (plus an optional scannable QR code to join).

**Why this priority**: Without a discoverable hotspot and visible password on the screen, a user cannot start Wi-Fi setup on a keyboardless device (FR-19, Q2, Q3, AC-13).

**Independent Test**: Boot the device with empty network settings; confirm the screen renders in under 2 seconds, the hotspot `TeaTimer-XXXX` appears on a phone's Wi-Fi list requiring WPA2 password authentication, and the on-screen banner shows `"Wi-Fi kurulumu: TeaTimer-XXXX ağına bağlanın"` together with the 8-character password (and optional QR code).

**Acceptance Scenarios**:

1. **Given** the device has no saved Wi-Fi credentials, **When** it powers on, **Then** within 2 seconds the main screen renders normally and the device opens a WPA2-protected hotspot named `TeaTimer-XXXX` (where `XXXX` are the last 2 bytes of the device's unique hardware address in uppercase hexadecimal) with an 8-character password deterministically derived from that hardware address (FR-19, Q2, NFR-2, AC-13, AC-28).
2. **Given** the first-boot hotspot is active, **When** the user looks at the main screen, **Then** a banner displays `"Wi-Fi kurulumu: TeaTimer-XXXX ağına bağlanın"` along with the 8-character hotspot password (and optionally a scannable Wi-Fi join QR code) using legible Turkish text with zero missing glyphs (FR-19, Q2, Q3, AC-8, AC-13).
3. **Given** the provisioning banner is shown on the main screen, **When** a user needs to brew tea before configuring Wi-Fi, **Then** the user can dismiss the banner (or tap outside / close it) and use **Demledim, başlat** and **Sıfırla** normally, and can reopen the banner at any time by tapping the header Wi-Fi icon.

---

### User Story 2 - Captive portal Wi-Fi setup page on Android and iOS (Priority: P1)

When a user connects an Android or iOS smartphone to the `TeaTimer-XXXX` hotspot, the device's Turkish Wi-Fi setup page opens automatically without requiring the user to type an address or have internet access. The page lists nearby Wi-Fi networks, provides fields to enter a network name manually and type a password, and offers a Save button.

**Why this priority**: Automatic captive-portal launch and offline rendering make phone-based setup effortless for non-technical office staff (FR-20, AC-13).

**Independent Test**: Join `TeaTimer-XXXX` from both an Android phone and an iOS phone (with cellular data off or while connected only to the hotspot); confirm the setup page opens automatically, loads completely offline with no broken external assets, lists nearby Wi-Fi networks, and allows selecting a network or typing a custom network name and password.

**Acceptance Scenarios**:

1. **Given** the device hotspot is active, **When** a user connects to `TeaTimer-XXXX` from an Android or iOS phone, **Then** the phone automatically detects the captive portal and opens the device's Wi-Fi setup page (and any typed web address also redirects to the setup page) (FR-20, AC-13).
2. **Given** the Wi-Fi setup page is open over the hotspot with no internet connection, **When** the page finishes loading, **Then** it displays entirely in Turkish with no missing styles or scripts, shows a list of nearby scanned Wi-Fi networks (with a way to refresh the scan), a manual network-name field, a password field, and a Save button (FR-20, AC-13).
3. **Given** the user taps a network from the scanned list, **When** the network is selected, **Then** its name fills into the network-name field so the user only needs to enter the password (or leave it empty for an open network) and tap Save.

---

### User Story 3 - Connect, verify credentials, show IP, and turn off hotspot (Priority: P1)

After the user taps Save on the setup page, the device attempts to join the chosen office Wi-Fi network while keeping the hotspot up long enough to report the result. On success, the device remembers the credentials, shows its new local network address both on the phone's setup page and on the device screen, and shuts off the hotspot after about 30 seconds. If the password is wrong or no network address is obtained within 20 seconds, the setup page displays a clear Turkish error message and keeps the hotspot active so the user can retry.

**Why this priority**: Clear feedback on both success and failure avoids locking users out of provisioning when a password is mistyped (FR-21, AC-14, AC-15).

**Independent Test**: Submit a wrong password first and verify an error appears on the phone within 20 seconds while the hotspot stays up; then submit valid office Wi-Fi credentials and verify the device connects, displays its new local IP on the setup page and on screen, turns off the hotspot ~30 seconds later, and reconnects automatically after a power cycle.

**Acceptance Scenarios**:

1. **Given** the user is on the setup page and submits valid Wi-Fi credentials, **When** the device connects to the office network and obtains an address, **Then** the setup page displays the new local IP address, the device screen transitions out of provisioning and shows the connected state (and briefly shows the new IP), the credentials are saved persistently, and the hotspot shuts down automatically after approximately 30 seconds (FR-21, AC-14).
2. **Given** the device has successfully saved valid credentials, **When** the device is power-cycled, **Then** it automatically reconnects to that office network without opening the setup hotspot (FR-21, AC-14).
3. **Given** the user submits a wrong password or an unreachable network name, **When** authentication fails or no network address is obtained within 20 seconds, **Then** the setup page shows a clear Turkish error message, the invalid credentials do NOT replace the hotspot session, and the hotspot remains active so the user can immediately correct the password and try again (FR-21, AC-15).

---

### User Story 4 - Automatic reconnection with backoff and 2-minute fallback hotspot (Priority: P1)

On subsequent power-ups, the device automatically tries to join the remembered Wi-Fi network, retrying with growing delays (1, 2, 4 … up to 60 seconds) if the router is temporarily unavailable. If it still cannot connect after 2 minutes, it opens the `TeaTimer-XXXX` hotspot again as a fallback so someone can reconfigure it, while continuing to retry the saved network in the background; as soon as the router comes back, the device connects automatically and closes the fallback hotspot.

**Why this priority**: Office routers restart or change passwords; the device must recover unattended after outages yet remain reachable for reconfiguration when a network permanently disappears (FR-22, AC-16).

**Independent Test**: Save valid credentials, power off the router (or move out of range), reboot the device, verify backoff retries and header connecting state, verify the fallback hotspot activates after 120 seconds while retries continue, then power the router back on and verify the device connects automatically and turns off the fallback hotspot.

**Acceptance Scenarios**:

1. **Given** the device has saved credentials and the router is reachable at boot, **When** the device powers on, **Then** it connects automatically in the background without opening the hotspot (FR-22).
2. **Given** the device has saved credentials and the router is off at boot, **When** connection attempts fail, **Then** the device retries with exponential backoff (1 s, 2 s, 4 s, 8 s, 16 s, 32 s, capped at 60 s) without writing to persistent storage and without blocking the screen (FR-22, NFR-3, AC-16, AC-29).
3. **Given** the device has been unable to connect for 120 seconds, **When** the 2-minute threshold passes, **Then** the device opens the fallback hotspot (`TeaTimer-XXXX`) so a user can connect and configure a different network, while continuing background reconnection attempts to the remembered network (FR-22, AC-16).
4. **Given** the device is in fallback hotspot mode and the original router becomes available again, **When** a background retry succeeds, **Then** the device connects to the office network, updates the header status to connected, and shuts down the fallback hotspot after approximately 30 seconds (FR-22, AC-16).

---

### User Story 5 - Header Wi-Fi status icon and tap information (Priority: P1)

The Wi-Fi icon in the main screen's header communicates the current network state at a glance—not configured / hotspot active, connecting, connected, or failed / fallback hotspot—and responds to a single tap with the right contextual information (network name and IP toast when connected, target network name while connecting, or the provisioning banner info when the hotspot is active).

**Why this priority**: Users need immediate visual confirmation of connectivity and an easy way to read the device's IP address on the screen (FR-24, `docs/design/ui-spec.md §2`, D3).

**Independent Test**: Walk the device through all four states (no credentials, connecting, connected, fallback after 120 s) and verify the header icon appearance and tap behaviour in every state.

**Acceptance Scenarios**:

1. **Given** no Wi-Fi is configured and the provisioning hotspot is active, **When** the user views the header, **Then** the Wi-Fi icon appears in the muted colour with a small `"AP"` badge; tapping it shows the provisioning banner with hotspot name and password (FR-24, `docs/design/ui-spec.md §2`).
2. **Given** the device is actively connecting to a saved Wi-Fi network, **When** the user views the header, **Then** the Wi-Fi icon blinks at 1 Hz; tapping it briefly displays the target network name (SSID) for 3 seconds (FR-24, `docs/design/ui-spec.md §2`).
3. **Given** the device is connected to Wi-Fi with an assigned IP address, **When** the user views the header, **Then** the Wi-Fi icon appears steady in the connected style; tapping it shows a toast displaying both the IP address and the connected network name (SSID) for 3 seconds (FR-24, `docs/design/ui-spec.md §2`).
4. **Given** connection has failed for 2 minutes and the fallback hotspot is active, **When** the user views the header, **Then** a warning icon appears in the warning accent colour; tapping it shows the provisioning banner info with the hotspot name and password (FR-24, `docs/design/ui-spec.md §2`).
5. **Given** any Wi-Fi state, **When** the user taps the Wi-Fi icon, **Then** its touch target is at least 56×56 px so it is easy to hit reliably without accidentally tapping the adjacent sound icon (`docs/design/ui-spec.md §1.2, §6`, D3).

---

### User Story 6 - Forget saved Wi-Fi via 3-second long press and confirmation (Priority: P2)

When moving the tea timer to a different office or resetting its Wi-Fi setup, a user holds the header Wi-Fi icon for 3 seconds. A Turkish confirmation dialog asks whether to forget the saved network; confirming clears the stored credentials and starts the provisioning hotspot immediately, while cancelling leaves the current connection untouched.

**Why this priority**: Provides a deliberate, accidental-tap-proof way to reset Wi-Fi directly on the device without needing a computer or web browser (FR-23, AC-17).

**Independent Test**: While connected (and also while connecting or in fallback mode), hold the header Wi-Fi icon for 3 seconds, tap Cancel and verify Wi-Fi remains unchanged; hold again for 3 seconds, tap Confirm and verify credentials are forgotten, the provisioning hotspot starts, the banner appears, and after a reboot the device still has no saved credentials.

**Acceptance Scenarios**:

1. **Given** the device is on the main screen (connected, connecting, or in fallback mode), **When** the user presses and holds the header Wi-Fi icon for 3 seconds, **Then** a modal confirmation dialog in Turkish opens over a dimmed backdrop asking whether to forget the saved Wi-Fi network, with **İptal** (Cancel) and **Unut** (Confirm) buttons of at least 48×48 px touch area (FR-23, AC-17, `docs/design/ui-spec.md §6, §7`).
2. **Given** the forget-Wi-Fi confirmation dialog is open, **When** the user taps **İptal**, **Then** the dialog closes and the saved Wi-Fi credentials and active connection remain completely unchanged.
3. **Given** the forget-Wi-Fi confirmation dialog is open, **When** the user taps **Unut** (Confirm), **Then** the stored Wi-Fi credentials are erased from persistent storage, the device disconnects from the current network, starts the provisioning hotspot (`TeaTimer-XXXX`), updates the header icon to muted + `"AP"`, and displays the provisioning banner (FR-23, AC-17).
4. **Given** the user confirmed forgetting Wi-Fi, **When** the device is power-cycled, **Then** it boots directly into first-boot provisioning mode with no saved credentials (AC-17).

---

### User Story 7 - Non-blocking UI and drift-free display during Wi-Fi activity (Priority: P1)

All Wi-Fi activity—hotspot operation, network scanning, connection attempts, failures, captive-portal page loads, and sustained network traffic—runs completely in the background so the main screen remains responsive, the brew timer never stalls, and the display image stays rock-steady with no visible drift or flicker during extended operation.

**Why this priority**: Tea brewing is the primary job of the device; network hiccups or radio traffic must never compromise touch responsiveness, timing accuracy, or display legibility (FR-25, NFR-1, AC-18, AC-19).

**Independent Test**: Start a brew timer while Wi-Fi is scanning, connecting, failing to connect, and serving repeated status/portal requests; verify no UI or timer stall exceeds 100 ms, elapsed time ticks cleanly at 1 Hz, and run a 30-minute continuous Wi-Fi traffic soak while inspecting the screen for any horizontal shift, tearing, or flicker.

**Acceptance Scenarios**:

1. **Given** a brew is running while Wi-Fi is scanning nearby networks, connecting, failing, or serving the captive portal page, **When** the user watches the elapsed timer and taps UI controls (Start/Reset/Settings/Mute), **Then** no visible freeze or input stall longer than 100 ms occurs and elapsed time continues ticking smoothly at 1 Hz (FR-25, NFR-1, AC-18).
2. **Given** the device is connected to Wi-Fi (or running the hotspot) with active network traffic for 30 continuous minutes, **When** the display is inspected throughout and at the end of the 30-minute soak, **Then** there is no visible image drift, horizontal shift, tearing, or flicker (AC-19, `docs/hardware/hardware.md §8`).
3. **Given** the device is powered on with or without saved credentials, **When** measuring time from power-on to the first rendered screen frame, **Then** the first frame appears in under 2 seconds because Wi-Fi startup does not block screen initialization (NFR-2, AC-28).

---

### Edge Cases

- **Open (passwordless) Wi-Fi networks**: Submitting a network name with an empty password on the setup page MUST be allowed so open office guest networks can be provisioned without artificial validation errors.
- **Hidden or un-scanned networks**: Users MUST be able to type a network name manually even if it does not appear in the scanned list (e.g., hidden SSID or weak signal).
- **Empty, short, or overlong credentials**: Submitting an empty network name, a network name exceeding standard Wi-Fi length limits (32 bytes), or a non-empty password outside WPA/WPA2 length limits (fewer than 8 characters or more than 63 characters; empty password remains allowed for open networks) MUST be rejected with a clear Turkish validation error on the setup page without crashing or disconnecting the hotspot.
- **Scanning while a phone is connected to the hotspot**: Triggering a nearby-network scan while the user's phone is connected to `TeaTimer-XXXX` MUST keep the hotspot session usable and return a usable list of networks without dropping the setup page permanently.
- **Tapping Save twice or rapid requests**: Pressing Save while a connection test is already in progress MUST NOT corrupt state or start overlapping tests; the page should disable Save during the test or cleanly report that a test is already running.
- **Hotspot stays reachable during failed test**: When a submitted credential test fails (wrong password or 20-second timeout), the device MUST stay in hotspot mode on `192.168.4.1` so the user's phone does not lose the setup page before seeing the error.
- **Long-press while already in first-boot provisioning (no saved credentials)**: Holding the Wi-Fi icon for 3 seconds when no credentials are saved should either be a harmless no-op or clearly inform the user that no network is saved, without crashing or writing to storage.
- **Forgetting Wi-Fi while a brew is running**: Confirming Forget Wi-Fi MUST NOT reset, pause, or disturb an active brew timer.
- **Banner and overlay coexistence**: Opening the settings overlay, the `"Çay hazır!"` ready toast, or the forget confirmation dialog MUST layer cleanly without leaving stuck or overlapping popups; dismissing the Wi-Fi tap toast (after 3 s or on touch) MUST not trigger buttons underneath.
- **Short tap vs. 3-second long press on Wi-Fi icon**: A normal tap (< 3 s) MUST show the contextual tap info (IP toast or banner) and NEVER open the forget dialog; releasing after 3 seconds MUST open the confirmation dialog without immediately forgetting anything.
- **Zero periodic storage writes**: Background reconnection retries, backoff cycles, network scans, captive portal loads, and status polling MUST perform 0 writes to persistent storage; storage writes happen ONLY when saving valid credentials or confirming Forget (NFR-3, AC-29).
- **Turkish text rendering**: All user-visible Turkish strings on the screen (banner, tap toasts, forget dialog) and on the captive portal page MUST render cleanly with zero missing-glyph boxes (`ş ğ ı İ ç ö ü â`, AC-8).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: When the device boots with no saved Wi-Fi credentials, it MUST start a WPA2-protected hotspot named `TeaTimer-XXXX` (last 2 bytes of the device's hardware address in uppercase hexadecimal) with an 8-character password deterministically derived from that hardware address and gateway IP `192.168.4.1` (`FR-19`, `Q2`, `AC-13`).
- **FR-002**: Whenever the provisioning hotspot is started for first-boot setup (or when requested by tapping the Wi-Fi icon while a hotspot is active), the main screen MUST display a Turkish banner reading `"Wi-Fi kurulumu: TeaTimer-XXXX ağına bağlanın"` together with the 8-character hotspot password, and MAY include a scannable Wi-Fi join QR code; the banner MUST be dismissible so the brew controls remain usable (`FR-19`, `Q2`, `Q3`, `AC-13`).
- **FR-003**: While the hotspot is active, the device MUST run a captive portal that resolves all domain lookups to `192.168.4.1` and responds to standard Android and iOS captive-portal probes by redirecting to the setup page so phones open it automatically without internet access (`FR-20`, `AC-13`).
- **FR-004**: The device MUST serve a self-contained Turkish Wi-Fi setup page over the hotspot (with zero external network dependencies) that lists nearby scanned Wi-Fi networks, provides a refresh action, a manual network-name input, a password input (supporting open networks with empty password), and a Save button (`FR-20`, `FR-26`, `AC-13`).
- **FR-005**: When the user submits Wi-Fi credentials from the setup page, the device MUST test connecting to the target network asynchronously while keeping the hotspot active during the test (`FR-21`, `AC-14`, `AC-15`).
- **FR-006**: If the credential test succeeds and obtains a local IP address, the device MUST save the credentials persistently, display the new IP address both on the setup page and on the device screen, and automatically turn off the hotspot after approximately 30 seconds (`FR-21`, `AC-14`).
- **FR-007**: If the credential test fails (wrong password, unreachable network, or no IP address within 20 seconds), the setup page MUST display a clear Turkish error message within 20 seconds and the hotspot MUST remain active for immediate retry (`FR-21`, `AC-15`).
- **FR-008**: On subsequent boots with saved credentials, the device MUST connect automatically in the background without opening the hotspot; on disconnect or failure, it MUST retry with exponential backoff starting at 1 s and doubling up to a 60 s cap (1, 2, 4, 8, 16, 32, 60 s) (`FR-22`, `AC-16`).
- **FR-009**: If the device fails to connect to its saved network for 120 continuous seconds, it MUST start the fallback hotspot (`TeaTimer-XXXX`, same MAC-derived password and captive portal) while continuing background reconnection attempts; if the saved network becomes reachable again and connects, the device MUST transition to connected and turn off the fallback hotspot after approximately 30 seconds (`FR-22`, `AC-16`).
- **FR-010**: The header Wi-Fi icon (touch target ≥56×56 px) MUST visually distinguish four states: (a) not configured / provisioning hotspot active — muted Wi-Fi icon with `"AP"` badge; (b) connecting — blinking Wi-Fi icon (1 Hz); (c) connected — steady connected Wi-Fi icon; (d) failed / fallback hotspot active — warning icon in warning colour (`FR-24`, `D3`, `docs/design/ui-spec.md §2, §6`).
- **FR-011**: A short tap on the header Wi-Fi icon MUST display contextual feedback for each state: provisioning banner info when hotspot or fallback hotspot is active, target SSID for 3 seconds while connecting, and both IP address and SSID for 3 seconds when connected (`FR-24`, `docs/design/ui-spec.md §2`).
- **FR-012**: A 3-second long press on the header Wi-Fi icon when credentials exist MUST open a Turkish modal confirmation dialog (buttons ≥48×48 px); confirming MUST erase the stored credentials, disconnect from the network, and immediately enter provisioning hotspot mode (without disturbing any running brew), while cancelling MUST leave credentials and connection unchanged (`FR-23`, `AC-17`, `docs/design/ui-spec.md §6, §7`).
- **FR-013**: All Wi-Fi operations (hotspot, DNS/captive portal, web setup page, scanning, connecting, reconnecting, forgetting) MUST run non-blockingly so the UI and brew timer never freeze longer than 100 ms, boot to first frame stays under 2 seconds, and 30 minutes of continuous Wi-Fi activity produces no visible display drift or flicker (`FR-25`, `NFR-1`, `NFR-2`, `AC-18`, `AC-19`, `AC-28`).
- **FR-014**: Persistent storage writes for Wi-Fi MUST happen ONLY on explicit user actions (saving credentials or confirming Forget), never periodically during idle, brewing, scanning, or reconnection retries, and every write MUST be logged (`NFR-3`, `AC-29`).
- **FR-015**: All on-device user-visible Turkish strings for Wi-Fi status, banner, toasts, and forget confirmation dialog MUST live in the single application string table and render cleanly with zero missing-glyph boxes (`FR-2`, `AC-8`).
- **FR-016**: The Wi-Fi setup endpoints and status responses MUST require no login/authentication in v1 (LAN/hotspot-only device) and MUST reject malformed input cleanly without crashing (`Q5`, `FR-28`).

### Key Entities

- **Wi-Fi Connection State**: Current lifecycle state of device networking — `NO_CREDENTIALS` / `PROVISIONING_HOTSPOT`, `CONNECTING`, `CONNECTED`, `TESTING_CREDENTIALS`, and `FALLBACK_HOTSPOT` — together with active network name (SSID), assigned IP address, signal strength, and last failure reason.
- **Device Hotspot Profile**: Deterministic per-device provisioning access point identity consisting of SSID (`TeaTimer-XXXX`), 8-character MAC-derived WPA2 password, and gateway address (`192.168.4.1`).
- **Scanned Network Entry**: Nearby Wi-Fi network discovered during provisioning (network name, signal strength, open vs. secured indicator) shown on the captive setup page.
- **Stored Wi-Fi Credentials**: Persisted target network name and password written only when the user saves valid credentials and cleared when the user confirms Forget.
- **On-Screen Provisioning Banner & Status Toast**: Transient UI overlays showing either the hotspot join details (name, password, optional QR code) or brief 3-second connection details (IP + SSID or connecting SSID).

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: Acceptance criteria `AC-13`, `AC-14`, `AC-15`, `AC-16`, `AC-17`, `AC-18`, and `AC-19` all pass on the physical device, with the exact Android and iOS phone models and OS versions recorded in the slice verification log.
- **SC-002**: On first boot with empty storage, the main screen renders in under 2 seconds (`AC-28`), the `TeaTimer-XXXX` hotspot is discoverable, and both an Android phone and an iOS phone automatically open the Turkish setup page with 0 external internet requests (`AC-13`).
- **SC-003**: Submitting valid Wi-Fi credentials connects the device, displays the assigned IP on both the setup page and the device screen, turns off the hotspot within 30 s (±5 s), and automatically reconnects after a full power cycle (`AC-14`).
- **SC-004**: Submitting an incorrect password displays a Turkish error on the setup page within 20 seconds while keeping the hotspot reachable for a successful retry on the next attempt (`AC-15`).
- **SC-005**: Booting with the router powered off triggers exponential backoff retries with 0 persistent storage writes (`AC-29`), activates the fallback hotspot at 120 seconds (±5 s), and automatically reconnects and closes the fallback hotspot after the router returns (`AC-16`).
- **SC-006**: Holding the header Wi-Fi icon for 3 seconds and confirming clears stored credentials, restarts the hotspot within 5 seconds, and remains unconfigured after reboot (`AC-17`).
- **SC-007**: Across scanning, connecting, failing, and serving setup traffic while a brew runs, 0 UI or timer stalls exceed 100 ms (`AC-18`), and a 30-minute continuous Wi-Fi traffic soak produces 0 visible display drift or flicker (`AC-19`).

## Assumptions

- **Out of scope for this slice**: Internet clock synchronization / SNTP and brew resume across power cuts (slice 07), the full web settings page for brew intervals, time zone, device info, and buzzer test (slice 08 — this slice delivers only the minimal Wi-Fi setup page and Wi-Fi endpoints in shapes ready for slice 08 to extend), and web authentication (`Q5`: none in v1, LAN/hotspot-only device).
- **Hotspot security (`Q2`)**: WPA2-PSK with an 8-character password deterministically derived from the device's hardware MAC address (using an easy-to-read alphanumeric alphabet without ambiguous characters such as `0`/`O` or `1`/`I`/`l`), printed clearly on the on-screen banner so users can type it easily.
- **QR code (`Q3`)**: Including a scannable `WIFI:T:WPA;S:<ssid>;P:<pw>;;` QR code inside the on-screen provisioning banner is optional and included if it fits cleanly within the screen layout and build budget without affecting boot time or display stability.
- **2.4 GHz networks only**: The hardware supports 2.4 GHz 802.11 b/g/n Wi-Fi (`docs/hardware/hardware.md §1`), so 5 GHz-only networks will not appear in scans.
- **Captive portal OS behaviour**: Modern Android and iOS phones automatically pop up the captive portal sign-in sheet upon joining a hotspot that intercepts standard connectivity probes; if a particular phone OS suppresses auto-popup, navigating to `http://192.168.4.1/` directly still loads the identical setup page.
- **Single-language UI**: Both the on-device UI overlays and the captive setup page are in Turkish (`FR-2`, `AC-8`).
- **Connected Wi-Fi icon colour**: Uses `ok` green (`#7FC79A`, per `docs/design/ui-spec.md §3.2`) to clearly distinguish the steady connected state from muted (`AP`) and warning (`#F2B866`) states.
