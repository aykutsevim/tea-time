# docs — Tea Timer implementation roadmap (Spec Kit)

This folder turns the handover pack (`handover/`) into an ordered set of **Spec Kit slices**. Each slice is one Spec Kit feature (one `specs/NNN-*` folder, one feature branch) that ends in a state you can build, flash and check on the Waveshare ESP32-S3-Touch-LCD-4.3.

| File | What it is |
|---|---|
| [roadmap.md](roadmap.md) | The plan: slice order, dependency graph, Spec Kit workflow per slice, requirement coverage, risks |
| [decisions.md](decisions.md) | Conflicts between the handover specs and the UI design, with the default chosen for each. Confirm before slice 03 |
| [ui-design-reference.md](ui-design-reference.md) | The main-screen design (Design canvas linked from `handover/04-ui-spec.md`) written down as layout, palette and type tokens, so specs don't depend on a private link |
| [slices/00-constitution.md](slices/00-constitution.md) | One-time repo setup + `/speckit-constitution` prompt |
| [slices/01-board-bringup.md](slices/01-board-bringup.md) | M1 — project skeleton, ported board code, blank LVGL screen |
| [slices/02-brew-model.md](slices/02-brew-model.md) | M2 — pure C brew state logic + host tests |
| [slices/03-main-screen.md](slices/03-main-screen.md) | M3 — main screen UI, Turkish fonts, images, Start/Reset |
| [slices/04-settings-overlay.md](slices/04-settings-overlay.md) | M4a — NVS settings + on-device interval overlay |
| [slices/05-sound-alerts.md](slices/05-sound-alerts.md) | M4b — buzzer driver + alert patterns + "Çay hazır!" toast |
| [slices/06-wifi-provisioning.md](slices/06-wifi-provisioning.md) | M5 — SoftAP, captive portal, STA connect/fallback, Wi-Fi icon |
| [slices/07-time-sync.md](slices/07-time-sync.md) | M6 — SNTP, time zone, date/time on screen, brew resume |
| [slices/08-web-settings.md](slices/08-web-settings.md) | M7 — REST API + embedded settings page |
| [slices/09-hardening.md](slices/09-hardening.md) | M8 — zero warnings, full acceptance run, release README |

## How to use a slice file

Each slice file has the same sections:

1. **Goal / scope / depends on / requirements covered**
2. **`/speckit-specify` prompt** — paste it after the command. It describes *what* and *why* (no stack details).
3. **`/speckit-plan` prompt** — paste it after the command once the spec is reviewed. It carries the *how* (ESP-IDF, LVGL 8.4, components, threading rules).
4. **Notes for tasks / implement** (where needed) — what to watch for in `/speckit-tasks` and `/speckit-implement`.
5. **Done when** — the on-device check that closes the slice.

Start with [roadmap.md](roadmap.md).
