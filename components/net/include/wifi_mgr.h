/*
 * Wi-Fi provisioning & connection state machine (Core 0, no LVGL).
 * Contract: specs/007-wifi-provisioning/contracts/net-web-api.md §1
 */
#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "esp_err.h"
#include "esp_event.h"

#ifdef __cplusplus
extern "C" {
#endif

#define WIFI_MGR_SCAN_MAX 20

ESP_EVENT_DECLARE_BASE(NET_EVENT);

typedef enum {
    NET_EVENT_STATE_CHANGED = 1,
    NET_EVENT_GOT_IP,
    NET_EVENT_LOST_IP,
} net_event_id_t;

typedef enum {
    WIFI_MGR_STATE_AP_PROVISIONING = 0,
    WIFI_MGR_STATE_STA_CONNECTING,
    WIFI_MGR_STATE_STA_CONNECTED,
    WIFI_MGR_STATE_APSTA_FALLBACK,
    WIFI_MGR_STATE_TESTING,
} wifi_mgr_state_t;

typedef enum {
    WIFI_MGR_TEST_IDLE = 0,
    WIFI_MGR_TEST_IN_PROGRESS,
    WIFI_MGR_TEST_SUCCESS,
    WIFI_MGR_TEST_FAIL_AUTH,
    WIFI_MGR_TEST_FAIL_NO_AP,
    WIFI_MGR_TEST_FAIL_TIMEOUT,
} wifi_mgr_test_result_t;

typedef struct {
    wifi_mgr_state_t state;
    bool ap_active;
    bool has_creds;
    char ssid[33];
    char ip[16];
    int8_t rssi;
    char ap_ssid[20];
    char ap_password[12];
    wifi_mgr_test_result_t test_result;
} wifi_mgr_status_t;

typedef struct {
    char ssid[33];
    int8_t rssi;
    bool auth;
} wifi_mgr_scan_entry_t;

/* Initialize Wi-Fi netifs, driver (Core 0), timers, and start state machine asynchronously.
 * Must be called after nvs_flash_init(), esp_event_loop_create_default(), esp_netif_init().
 * Zero NVS writes during start. Non-blocking. */
esp_err_t wifi_mgr_start(void);

/* Copy current Wi-Fi status snapshot under mutex. Thread-safe. No-op if out == NULL. */
void wifi_mgr_get_status(wifi_mgr_status_t *out);

/* Queue an asynchronous credential test (20 s timeout) on Core 0 via internal sys_evt command.
 * Non-blocking (< 1 ms on caller thread).
 * Returns ESP_ERR_INVALID_ARG on invalid ssid/pw, ESP_ERR_INVALID_STATE if a test is already running.
 * On success: saves credentials to WIFI_STORAGE_FLASH (logged), emits NET_EVENT_GOT_IP, turns AP off after 30 s.
 * On failure: sets test_result to FAIL_*, restores previous state (0 NVS writes), emits NET_EVENT_STATE_CHANGED. */
esp_err_t wifi_mgr_set_credentials(const char *ssid, const char *password);

/* Queue an asynchronous credential erase + AP_PROVISIONING restart on Core 0 via internal sys_evt command.
 * Strictly non-blocking (< 1 ms on caller thread — safe to call from LVGL task or HTTP task).
 * Core-0 handler erases WIFI_STORAGE_FLASH (logged), disconnects STA, and starts SoftAP + captive_dns. */
esp_err_t wifi_mgr_forget(void);

/* Populate out[0..max_entries-1] with scanned nearby networks (deduplicated, sorted by RSSI desc).
 * When force_refresh is false and cache is < 15 s old (or STA is busy connecting/testing), returns cache immediately.
 * When a fresh scan is triggered, waits up to 5 s (must be called from a non-LVGL task, e.g., HTTP handler). */
esp_err_t wifi_mgr_scan(wifi_mgr_scan_entry_t *out, size_t max_entries, size_t *out_count, bool force_refresh);

#ifdef __cplusplus
}
#endif
