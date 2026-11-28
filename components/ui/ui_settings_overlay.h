/*
 * On-device modal interval settings overlay (FR-8, docs/design/ui-spec.md §5 & §7).
 * Contract: specs/005-settings-overlay/contracts/settings-api.md §2.
 */
#pragma once

/* Open the modal "Demleme Süreleri" overlay on lv_layer_top().
 * Must be called from the LVGL task (or under board_lvgl_lock()).
 * No-op if the overlay is already open (FR-015). */
void ui_settings_overlay_open(void);
