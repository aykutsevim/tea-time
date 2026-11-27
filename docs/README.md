# Tea Timer — documentation

## What this is

**Tea Timer** is a single-screen tea brew timer for the office, running on a Waveshare ESP32-S3-Touch-LCD-4.3. It shows at a glance whether the tea in the pot is brewing, fresh, perfect, over-steeped or spoiled. The UI language is Turkish.

It replaces a legacy app (in the legacy repository, `components/lvgl__lvgl/demos/tea_timer/`) that was a lightly edited copy of the LVGL *widgets* demo: it sat inside the vendored LVGL component, reused the demo's tabs, charts and colour picker, and hard-coded its brew timings. The new app keeps **only the main (Timer) page** and adds:

1. **Configurable brew-stage intervals**, stored in NVS.
2. **Wi-Fi provisioning by hotspot**: the device opens a SoftAP with a captive web page, the user enters local Wi-Fi credentials, and the device joins that network.
3. **Clock set from the internet** with SNTP.
4. **Current date and time** shown on the main page.

Plus sound alerts through an external buzzer and a small settings web page served by the device.

## Target summary

| Item | Value |
|------|-------|
| Board | Waveshare **ESP32-S3-Touch-LCD-4.3** (SKU 25948): https://docs.waveshare.com/ESP32-S3-Touch-LCD-4.3 |
| MCU | ESP32-S3-WROOM-1-**N16R8** (16 MB flash, 8 MB octal PSRAM). The legacy sdkconfig wrongly set 8 MB |
| Display / touch | 4.3" IPS 800×480 RGB565 (ST7262), GT911 capacitive touch, CH422G IO expander, on/off backlight |
| RTC | none on board. Time comes from SNTP |
| Framework | ESP-IDF 5.4.x (legacy used 5.4.0; Waveshare examples use 5.5.2, see decisions Q12) |
| GUI | LVGL 8.4.0 (the version the legacy code was proven on; see technical-spec §2 for the v9 option) |
| UI language | Turkish |

## Reading order

| # | Document | What it covers |
|---|---|---|
| 1 | [product/functional-spec.md](product/functional-spec.md) | Product requirements (FR-1…FR-34, NFR-1…NFR-5): brew states, texts, images, timer, configuration, Wi-Fi, clock, sound |
| 2 | [product/acceptance-criteria.md](product/acceptance-criteria.md) | Testable definition of done (AC-1…AC-36) |
| 3 | [product/decisions.md](product/decisions.md) | Open questions (Q1–Q15) and design-vs-spec decisions (D0–D12), each with its default. Confirm D0–D12 before slice 03 |
| 4 | [design/technical-spec.md](design/technical-spec.md) | Architecture, modules, tasks, NVS schema, HTTP API, build setup, milestones M1–M8 |
| 5 | [design/ui-spec.md](design/ui-spec.md) | 800×480 main-screen layout, UI states, palette, type scale, fonts with Turkish glyphs, overlay, toast |
| 6 | [hardware/hardware.md](hardware/hardware.md) | Device specs, GPIO map, CH422G EXIO map, LCD timings, buzzer wiring, flashing, sdkconfig, caveats. Datasheets in [hardware/datasheets/](hardware/datasheets/README.md) |
| 7 | [legacy/legacy-analysis.md](legacy/legacy-analysis.md) | What the old code did, what to keep, and bugs B1–B14 to leave behind. Legacy code status: [legacy/README.md](legacy/README.md) |
| 8 | [roadmap.md](roadmap.md) | Implementation plan: slice order, dependency graph, Spec Kit workflow, requirement coverage, risks |
| 9 | [slices/](#slices) | Ready-to-paste `/speckit-specify` and `/speckit-plan` prompts per slice |

Source images: [../assets/README.md](../assets/README.md). Board bring-up code to port in slice 01: [legacy/board_bringup/](legacy/README.md).

## Slices

| File | What it is |
|---|---|
| [slices/00-constitution.md](slices/00-constitution.md) | Repo reorganisation (done) + `/speckit-constitution` prompt |
| [slices/01-board-bringup.md](slices/01-board-bringup.md) | M1 — project skeleton, ported board code, blank LVGL screen |
| [slices/02-brew-model.md](slices/02-brew-model.md) | M2 — pure C brew state logic + host tests |
| [slices/03-main-screen.md](slices/03-main-screen.md) | M3 — main screen UI, Turkish fonts, images, Start/Reset |
| [slices/04-settings-overlay.md](slices/04-settings-overlay.md) | M4a — NVS settings + on-device interval overlay |
| [slices/05-sound-alerts.md](slices/05-sound-alerts.md) | M4b — buzzer driver + alert patterns + "Çay hazır!" toast |
| [slices/06-wifi-provisioning.md](slices/06-wifi-provisioning.md) | M5 — SoftAP, captive portal, STA connect/fallback, Wi-Fi icon |
| [slices/07-time-sync.md](slices/07-time-sync.md) | M6 — SNTP, time zone, date/time on screen, brew resume |
| [slices/08-web-settings.md](slices/08-web-settings.md) | M7 — REST API + embedded settings page |
| [slices/09-hardening.md](slices/09-hardening.md) | M8 — zero warnings, full acceptance run, release README |

## Working with slices

Each slice is one Spec Kit feature (one `specs/NNN-*` folder, one feature branch) that ends in a state you can build, flash and check on the device. Each slice file has:

1. **Goal / scope / depends on / requirements covered**
2. **`/speckit-specify` prompt** — paste it after the command. It describes *what* and *why* (no stack details).
3. **`/speckit-plan` prompt** — paste it after the command once the spec is reviewed. It carries the *how* (ESP-IDF, LVGL 8.4, components, threading rules).
4. **Notes for tasks / implement** (where needed) — what to watch for in `/speckit-tasks` and `/speckit-implement`.
5. **Done when** — the on-device check that closes the slice.

**Where to start:** slice 00's reorganisation is done (`specs/001-handover-reorg`). Next: run `/speckit-constitution` with the prompt in [slices/00-constitution.md](slices/00-constitution.md), then slice 01. Check every slice against [product/acceptance-criteria.md](product/acceptance-criteria.md).

## Folder map

```
assets/            source images (source of truth for image generation)
docs/
  product/         what: functional spec, acceptance criteria, decisions
  design/          how: technical spec, UI spec
  hardware/        board notes + datasheets
  legacy/          old app analysis, legacy code (reference only), board bring-up (port source)
  roadmap.md       implementation plan
  slices/          Spec Kit prompts per slice
specs/             Spec Kit feature folders (spec, plan, tasks per slice)
```
