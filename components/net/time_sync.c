/*
 * SNTP internet time synchronization and POSIX TZ application (FR-15..FR-18, no LVGL).
 * Contract: specs/008-time-sync/contracts/time-resume-api.md §3
 * Design:   specs/008-time-sync/research.md R1–R2
 */
#include "time_sync.h"

#include <inttypes.h>
#include <stdlib.h>
#include <sys/time.h>
#include <time.h>

#include "esp_event.h"
#include "esp_log.h"
#include "esp_netif_sntp.h"
#include "esp_sntp.h"

#include "settings.h"
#include "wifi_mgr.h"

static const char *TAG = "time_sync";

ESP_EVENT_DEFINE_BASE(TIME_EVENT);

static bool s_initialized;
static bool s_sntp_started;

static void apply_tz_from_settings(void)
{
    char tz[SETTINGS_TZ_MAX_LEN];
    settings_get_tz(tz, sizeof(tz));
    setenv("TZ", tz, 1);
    tzset();
    ESP_LOGI(TAG, "applied TZ '%s'", tz);
}

static void on_sntp_sync(struct timeval *tv)
{
    int64_t epoch = (tv != NULL) ? (int64_t)tv->tv_sec : (int64_t)time(NULL);
    ESP_LOGI(TAG, "SNTP synced: epoch=%" PRId64, epoch);
    (void)esp_event_post(TIME_EVENT, TIME_EVENT_SYNCED, NULL, 0, 0);
}

static void on_net_got_ip(void *arg, esp_event_base_t base, int32_t id, void *data)
{
    (void)arg;
    (void)base;
    (void)id;
    (void)data;
    if (!s_sntp_started) {
        s_sntp_started = true;
        ESP_LOGI(TAG, "starting SNTP (pool.ntp.org, time.google.com)");
        esp_err_t err = esp_netif_sntp_start();
        if (err != ESP_OK) {
            ESP_LOGW(TAG, "esp_netif_sntp_start failed: %s", esp_err_to_name(err));
        }
    } else {
        (void)esp_sntp_restart();
    }
}

static void on_settings_tz_changed(void *arg, esp_event_base_t base, int32_t id, void *data)
{
    (void)arg;
    (void)base;
    (void)id;
    (void)data;
    apply_tz_from_settings();
    (void)esp_event_post(TIME_EVENT, TIME_EVENT_TZ_CHANGED, NULL, 0, 0);
}

esp_err_t time_sync_start(void)
{
    if (s_initialized) {
        return ESP_OK;
    }

    apply_tz_from_settings();

    esp_sntp_config_t cfg = ESP_NETIF_SNTP_DEFAULT_CONFIG_MULTIPLE(
        2, ESP_SNTP_SERVER_LIST("pool.ntp.org", "time.google.com"));
    cfg.start = false;
    cfg.sync_cb = on_sntp_sync;

    esp_err_t err = esp_netif_sntp_init(&cfg);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "esp_netif_sntp_init failed: %s", esp_err_to_name(err));
        return err;
    }

    ESP_ERROR_CHECK(esp_event_handler_register(NET_EVENT, NET_EVENT_GOT_IP, on_net_got_ip, NULL));
    ESP_ERROR_CHECK(esp_event_handler_register(SETTINGS_EVENT, SETTINGS_EVENT_TZ_CHANGED,
                                               on_settings_tz_changed, NULL));

    s_initialized = true;
    return ESP_OK;
}

bool time_sync_is_valid(void)
{
    return (int64_t)time(NULL) > TIME_SYNC_VALID_EPOCH;
}

esp_err_t time_sync_set_tz(const char *tz)
{
    return settings_set_tz(tz);
}
