# Slice 07 — Internet time, date/time on screen, brew resume (M6)

**Feature short name:** `time-sync` · **Depends on:** 06
**Goal:** the clock is set from the internet, shown in Turkish in the header, the stage list shows real clock times, and a brew started with a valid clock survives a power cut.
**Requirements:** FR-14, FR-15, FR-16, FR-17 (device side), FR-18, FR-34 (activates quiet hours); decisions D8, D11; AC-20, AC-22, AC-23 (AC-21 completes in 08). Fixes B2.

## `/speckit-specify` prompt

```text
Feature: current date and time from the internet, and brews that survive a power cut.

Why: the board has no battery-backed clock. People want to see the date and time on the screen, and in the legacy app a power cut lost the running brew.

Stories:
- P1 — Before the clock is set, the header shows "--:--" and a small "Saat senkronize edilmedi"; the brew timer works normally (FR-18, AC-20).
- P1 — Within 30 s of the device getting a network address, the header shows the local date and time in Turkish, e.g. "27 Kasım 2026 Cuma" and "14:05" with small seconds, 24-hour, updated every second (FR-15, FR-16, AC-20).
- P1 — The time zone is a stored setting, default Istanbul (UTC+3, no DST); changing it updates the displayed time immediately (FR-17; the web form to change it comes with the settings page feature).
- P1 — If a brew is started while the clock is valid, it is remembered. After a power cut, once the clock is valid again, the brew resumes with elapsed = now − start (no alert sounds on resume). Sıfırla forgets it (FR-14, FR-32, AC-22).
- P1 — A brew started without a valid clock is not resumed after reboot, and nothing breaks (FR-14, AC-23).
- P2 — The stage list shows the clock time each stage starts once the clock is valid; before that only "+N dk" offsets (decision D8).
- P3 — Quiet hours from the sound feature become active once the clock is valid (FR-34).

Rules: time servers pool.ntp.org with time.google.com as fallback, resync about hourly. The stored brew start is written only on Start and erased on Sıfırla (NFR-3). A stored start more than 7 days old or in the future is discarded.
```

## `/speckit-plan` prompt

```text
Implementation plan for time-sync:

- components/net/time_sync.c/.h per docs/design/technical-spec.md §4.4: esp_netif_sntp with pool.ntp.org + time.google.com, started on NET_EVENT_GOT_IP, default IDF resync interval (1 h). Apply TZ with setenv("TZ") + tzset() at boot (from settings) and on change. "Clock valid" = time(NULL) > 1700000000. Emits TIME_EVENT_SYNCED. API: time_sync_start(), time_sync_is_valid(), time_sync_set_tz(const char*).
- components/settings: add tz (str ≤ 64, default "<+03>-3") and brew_start (i64) keys with settings_get_tz/settings_set_tz (fires SETTINGS_EVENT_TZ_CHANGED), settings_set_brew_start(int64)/settings_clear_brew_start()/settings_get_brew_start().
- components/brew_timer: on Start, if clock valid write brew_start = now_epoch; on Reset erase it; on TIME_EVENT_SYNCED (or at boot if valid), if brew_start present and not running: compute start_mono_us = now_mono_us − (now_epoch − brew_start)·1e6; discard if negative or > 7 days (docs/design/technical-spec.md §4.2); set a "resumed" flag so ui_alerts suppresses the transition sound (FR-32). All of this runs outside LVGL; UI picks it up via flag in the 250 ms timer.
- UI (Design B, docs/design/ui-spec.md §1.2): weekday line and date line from localtime_r with Turkish day/month names from ui_strings.c (no locale dependency), clock `HH:MM` in DM Mono 40 plus small `:SS` (needs a DM Mono 16 digits font — add it to tools/gen_fonts.mjs), update the clock only when the second changes; not-synced placeholders per D11; stage list times = start_epoch + threshold when valid, "—" otherwise.
- ui_alerts: enable quiet-hours check now that time is valid.
- Testing: host tests unchanged (optionally add a host test for the resume arithmetic if factored into a pure helper in brew_model). Device quickstart: AC-20 (time to first sync from log), AC-22 (start, wait 5 min, power off 2 min, power on → elapsed ≈ 7 min; then Sıfırla, reboot → idle), AC-23, AC-29 still holds (no periodic writes), TZ change via a temporary debug command or settings call until slice 08.
```

## Done when
- AC-20, AC-22, AC-23 pass on the board; AC-29 re-checked.
