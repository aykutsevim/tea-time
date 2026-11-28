/*
 * Main-screen Wi-Fi status icon, provisioning banner, tap toast, and forget confirmation dialog.
 * Contract: specs/007-wifi-provisioning/contracts/net-web-api.md §5
 * Threading (constitution III): called strictly on the LVGL task.
 */
#pragma once

#include <stdbool.h>
#include "lvgl.h"
#include "wifi_mgr.h"

/* Attach Wi-Fi presenter to the header Wi-Fi button created by ui_main.c.
 * Creates the "AP" badge child and registers short-tap + 3 s long-press handlers. */
void ui_wifi_init(lv_obj_t *wifi_btn);

/* Apply latest Wi-Fi snapshot on the LVGL task (only updates widgets on change).
 * When got_ip_event is true, auto-dismisses any open provisioning banner, and auto-shows the 3 s connected IP+SSID
 * toast whenever connecting from provisioning, credential testing, or fallback recovery (routine silent boot
 * reconnects stay unobtrusive; tapping the connected icon always shows IP+SSID for 3 s). */
void ui_wifi_update(const wifi_mgr_status_t *st, bool got_ip_event);
