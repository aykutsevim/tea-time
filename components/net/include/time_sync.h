/*
 * SNTP internet time synchronization and POSIX time-zone management (Core 0, no LVGL).
 * Contract: specs/008-time-sync/contracts/time-resume-api.md §3
 */
#pragma once

#include <stdbool.h>
#include <stdint.h>

#include "esp_err.h"
#include "esp_event.h"

#ifdef __cplusplus
extern "C" {
#endif

#define TIME_SYNC_VALID_EPOCH 1700000000LL

ESP_EVENT_DECLARE_BASE(TIME_EVENT);

typedef enum {
    TIME_EVENT_SYNCED = 1,
    TIME_EVENT_TZ_CHANGED,
} time_event_id_t;

/* Apply stored POSIX TZ via setenv("TZ") + tzset(), initialize esp_netif_sntp (pool.ntp.org +
 * time.google.com, hourly resync), and register NET_EVENT_GOT_IP / SETTINGS_EVENT_TZ_CHANGED handlers.
 * Non-blocking; 0 NVS writes. Call after settings_load() and esp_event_loop_create_default(). */
esp_err_t time_sync_start(void);

/* True when wall-clock time(NULL) > TIME_SYNC_VALID_EPOCH (1700000000). Thread-safe. */
bool time_sync_is_valid(void);

/* Persist and immediately apply a new POSIX TZ string (convenience wrapper over settings_set_tz()). */
esp_err_t time_sync_set_tz(const char *tz);

#ifdef __cplusplus
}
#endif
