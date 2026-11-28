/*
 * Embedded HTTP server for captive-portal Wi-Fi provisioning & LAN status (Core 0, no LVGL).
 * Contract: specs/007-wifi-provisioning/contracts/net-web-api.md §3–§4
 */
#pragma once

#include "esp_err.h"

#ifdef __cplusplus
extern "C" {
#endif

/* Start the single esp_http_server instance on port 80 (Core 0). Idempotent. */
esp_err_t web_server_start(void);

/* Stop the HTTP server if running. */
void web_server_stop(void);

#ifdef __cplusplus
}
#endif
