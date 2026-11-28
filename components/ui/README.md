# components/ui

The Tea Timer main screen on LVGL 8.4 — **Design B · Gece Ocağı** (dark theme, `docs/design/ui-spec.md`, decisions D0–D12).

## Structure

| File | Role |
|---|---|
| `include/ui.h` | `ui_main_create()` — call once from `app_main` with `board_lvgl_lock()` held |
| `ui_main.c` | screen build (left column: ring, halo, image, buttons; right column: header row with 1 Hz Turkish weekday/date, `HH:MM` + small `:SS` clock, gear, mute toggle, and Wi-Fi icon, text block, stage list with live `HH:MM` schedule), 250 ms refresh, `SETTINGS_EVENT` / `NET_EVENT` / `TIME_EVENT` dirty-flag drain, button handlers, debug options |
| `ui_alerts.c/.h` | non-blocking stage alert patterns (FRESH repeating + `"Çay hazır!"` toast on `lv_layer_top()`, PERFECT, SPOILED), boot/resume/skipped-stage suppression, mute & quiet-hours gate, buzzer Test helper |
| `ui_settings_overlay.c/.h` | modal `"Demleme Süreleri"` overlay on `lv_layer_top()` (520×360 Design B card, ±1/±5 min spinners, live `brew_model` validation, **Varsayılan**/**İptal**/**Kaydet**, **Sesli uyarı** switch + **Test** button) |
| `ui_wifi.c/.h` | header Wi-Fi icon states (muted + `"AP"` badge, 1 Hz blinking, steady `ok`, `warn` icon), dismissible provisioning banner (+ optional `lv_qrcode`), 3 s tap/connected toast pill, and 3 s long-press forget confirmation dialog |
| `ui_strings.c/.h` | **every** user-visible Turkish text (the only file allowed to contain them) |
| `ui_theme.c/.h` | dark palette tokens, per-state colours (`bar`, `dim`, `text`, `halo`, `btn_text`), shared styles |
| `ui_assets.h` | declarations of the generated fonts and images |
| `fonts/`, `images/` | **generated** — do not edit; see their READMEs and `tools/` |
| `Kconfig` | menu "Tea Timer UI" (below) |

## How state flows

```
brew_timer (running, elapsed_s)          esp_timer, no LVGL
settings   (thresholds, SETTINGS_EVENT)  NVS + mutex -> atomic dirty flag (no LVGL in callback)
        │
        ▼  every 250 ms (lv_timer, LVGL task) and immediately after Start / Sıfırla
brew_model (state, time to next, minutes, stage progress, elapsed text)   pure C, host-tested
        │
        ▼
RefreshCache in ui_main.c ── only changed values touch widgets ──► labels, arcs, marker, list rows
```

Rules (constitution II/III): no state rule lives in the UI — everything comes from `brew_model`; all LVGL calls run in the LVGL task or under the lock; widgets are updated only on change.

## Kconfig (menu "Tea Timer UI")

| Option | Default | Use |
|---|---|---|
| `CONFIG_TEA_UI_FORCE_STATE` | 0 | debug: 1–6 force IDLE…SPOILED (photos); buttons ignored |
| `CONFIG_TEA_UI_ELAPSED_OFFSET_S` | 0 | debug: add seconds to elapsed (e.g. 3590 to see 59:59 → 1:00:00) |
| `CONFIG_TEA_UI_GLYPH_TEST` | n | debug: Turkish glyph test box in every text font |
| `CONFIG_TEA_UI_PERF_LOG` | n | debug: log refresh max/avg once per minute |

Set them in a local `sdkconfig` (`idf.py menuconfig`); never commit debug settings (`sdkconfig` is not tracked).

## Regenerating assets

```sh
npm ci --prefix tools
node tools/gen_fonts.mjs      # DM Sans + DM Mono (tools/fonts/SOURCES.md), FontAwesome from LVGL
node tools/gen_images.mjs     # 156x156 keyed tea images from assets/images/
```

Both are deterministic; regenerated files must show no diff unless a source changed.
