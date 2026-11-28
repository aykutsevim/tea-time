/*
 * Wi-Fi provisioning & connection state machine (Core 0, no LVGL).
 * Contract: specs/007-wifi-provisioning/contracts/net-web-api.md §1
 * Design:   specs/007-wifi-provisioning/data-model.md §1, research.md R1–R6, R11
 *
 * Threading:
 *  - Every state mutation, esp_wifi_* call, WIFI_STORAGE_FLASH write, and captive_dns start/stop
 *    runs serially on the Core-0 default esp_event loop (sys_evt).
 *  - Public command APIs (wifi_mgr_set_credentials, wifi_mgr_forget) and esp_timer callbacks ONLY
 *    post lightweight internal events and return in < 1 ms (Constitution III, AC-18).
 *  - Read-only snapshots (wifi_mgr_get_status, wifi_mgr_scan cache) are protected by a static mutex.
 */
#include "wifi_mgr.h"
#include "captive_dns.h"

#include <inttypes.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "esp_event.h"
#include "esp_log.h"
#include "esp_mac.h"
#include "esp_netif.h"
#include "esp_timer.h"
#include "esp_wifi.h"
#include "freertos/FreeRTOS.h"
#include "freertos/event_groups.h"
#include "freertos/semphr.h"
#include "lwip/inet.h"
#include "mbedtls/sha256.h"

static const char *TAG = "wifi_mgr";

ESP_EVENT_DEFINE_BASE(NET_EVENT);
ESP_EVENT_DEFINE_BASE(NET_INTERNAL_EVENT);

typedef enum {
    NET_CMD_BOOT_START = 1,
    NET_CMD_SET_CREDS,
    NET_CMD_FORGET,
    NET_CMD_RECONNECT,
    NET_CMD_FALLBACK,
    NET_CMD_TEST_TIMEOUT,
    NET_CMD_AP_OFF,
    NET_CMD_START_SCAN,
} net_internal_cmd_t;

typedef struct {
    char ssid[33];
    char password[64];
} net_creds_cmd_t;

#define AP_CHANNEL               1u
#define AP_MAX_CLIENTS           2u
#define AP_IP_STR                "192.168.4.1"
#define BACKOFF_INIT_S           1u
#define BACKOFF_MAX_S            60u
#define FALLBACK_TIMEOUT_US      (120LL * 1000000LL)
#define TEST_TIMEOUT_US          (20LL * 1000000LL)
#define AP_OFF_DELAY_US          (30LL * 1000000LL)
#define INITIAL_SCAN_DELAY_US    (1000LL * 1000LL)
#define TEST_RETRY_DELAY_US      (1000LL * 1000LL)
#define SCAN_CACHE_TTL_US        (15LL * 1000000LL)
#define SCAN_WAIT_TIMEOUT_MS     5000u
#define SCAN_DONE_BIT            BIT0

/* Unambiguous 32-char alphabet (omits 0/O/1/I) for 8-char MAC-derived WPA2 password (research R3). */
static const char s_pw_alphabet[32] = "23456789ABCDEFGHJKLMNPQRSTUVWXYZ";

/* Synchronization primitives (static allocation, never freed). */
static StaticSemaphore_t s_mutex_buf;
static SemaphoreHandle_t s_mutex;
static StaticEventGroup_t s_scan_eg_buf;
static EventGroupHandle_t s_scan_eg;

/* Published read-only status & scan cache (guarded by s_mutex). */
static wifi_mgr_status_t s_pub_status;
static wifi_mgr_scan_entry_t s_scan_cache[WIFI_MGR_SCAN_MAX];
static wifi_mgr_scan_entry_t s_scan_work[WIFI_MGR_SCAN_MAX]; /* sys_evt scratch (off stack) */
static wifi_config_t s_wifi_cfg_work;                        /* sys_evt scratch (off stack) */
static size_t s_scan_count;
static int64_t s_scan_time_us;

/* Core-0 state machine variables (accessed ONLY on sys_evt after wifi_mgr_start()). */
static bool s_started;
static wifi_mgr_state_t s_state = WIFI_MGR_STATE_AP_PROVISIONING;
static wifi_mgr_state_t s_prev_state = WIFI_MGR_STATE_AP_PROVISIONING;
static wifi_mgr_test_result_t s_test_result = WIFI_MGR_TEST_IDLE;
static bool s_ap_active;
static bool s_has_creds;
static bool s_scan_in_progress;
static bool s_sta_connecting_now;
static int s_ignore_disc_count;

static char s_ap_ssid[20];
static char s_ap_password[12];
static char s_saved_ssid[33];
static char s_saved_pass[64];
static char s_active_ssid[33];
static char s_active_pass[64];
static char s_ip_str[16];
static int8_t s_rssi;

static uint32_t s_backoff_s = BACKOFF_INIT_S;
static uint8_t s_test_auth_fails;
static uint8_t s_test_no_ap_fails;

static esp_netif_t *s_netif_sta;
static esp_netif_t *s_netif_ap;

/* Timers (callbacks ONLY post NET_INTERNAL_EVENT to sys_evt, < 50 us). */
static esp_timer_handle_t s_reconnect_timer;
static esp_timer_handle_t s_fallback_timer;
static esp_timer_handle_t s_test_timer;
static esp_timer_handle_t s_ap_off_timer;
static esp_timer_handle_t s_initial_scan_timer;

static const char *state_name(wifi_mgr_state_t st)
{
    switch (st) {
    case WIFI_MGR_STATE_AP_PROVISIONING:
        return "AP_PROVISIONING";
    case WIFI_MGR_STATE_STA_CONNECTING:
        return "STA_CONNECTING";
    case WIFI_MGR_STATE_STA_CONNECTED:
        return "STA_CONNECTED";
    case WIFI_MGR_STATE_APSTA_FALLBACK:
        return "APSTA_FALLBACK";
    case WIFI_MGR_STATE_TESTING:
        return "TESTING";
    default:
        return "UNKNOWN";
    }
}

static void derive_ap_identity(void)
{
    uint8_t mac[6] = { 0 };
    ESP_ERROR_CHECK(esp_read_mac(mac, ESP_MAC_WIFI_SOFTAP));
    snprintf(s_ap_ssid, sizeof(s_ap_ssid), "TeaTimer-%02X%02X", mac[4], mac[5]);

    static const char prefix[] = "TeaTimer-AP:";
    uint8_t input[sizeof(prefix) - 1u + sizeof(mac)];
    memcpy(input, prefix, sizeof(prefix) - 1u);
    memcpy(input + sizeof(prefix) - 1u, mac, sizeof(mac));

    uint8_t digest[32] = { 0 };
    mbedtls_sha256(input, sizeof(input), digest, 0);
    for (int i = 0; i < 8; i++) {
        s_ap_password[i] = s_pw_alphabet[digest[i] & 0x1Fu];
    }
    s_ap_password[8] = '\0';
}

static void publish_status(net_event_id_t event_id)
{
    xSemaphoreTake(s_mutex, portMAX_DELAY);
    s_pub_status.state = s_state;
    s_pub_status.ap_active = s_ap_active;
    s_pub_status.has_creds = s_has_creds;
    memcpy(s_pub_status.ssid, s_active_ssid, sizeof(s_pub_status.ssid));
    memcpy(s_pub_status.ip, s_ip_str, sizeof(s_pub_status.ip));
    s_pub_status.rssi = s_rssi;
    memcpy(s_pub_status.ap_ssid, s_ap_ssid, sizeof(s_pub_status.ap_ssid));
    memcpy(s_pub_status.ap_password, s_ap_password, sizeof(s_pub_status.ap_password));
    s_pub_status.test_result = s_test_result;
    xSemaphoreGive(s_mutex);

    if (event_id != 0) {
        esp_event_post(NET_EVENT, (int32_t)event_id, NULL, 0, 0);
    }
}

static void stop_timer(esp_timer_handle_t t)
{
    if (t != NULL && esp_timer_is_active(t)) {
        (void)esp_timer_stop(t);
    }
}

static void start_oneshot(esp_timer_handle_t t, int64_t delay_us)
{
    stop_timer(t);
    ESP_ERROR_CHECK(esp_timer_start_once(t, (uint64_t)delay_us));
}

static void timer_post_cb(void *arg)
{
    net_internal_cmd_t cmd = (net_internal_cmd_t)(intptr_t)arg;
    (void)esp_event_post(NET_INTERNAL_EVENT, (int32_t)cmd, NULL, 0, 0);
}

static void fill_sta_config(wifi_config_t *cfg, const char *ssid, const char *pass)
{
    memset(cfg, 0, sizeof(*cfg));
    size_t slen = strlen(ssid);
    if (slen > sizeof(cfg->sta.ssid)) {
        slen = sizeof(cfg->sta.ssid);
    }
    memcpy(cfg->sta.ssid, ssid, slen);

    size_t plen = strlen(pass);
    if (plen > sizeof(cfg->sta.password)) {
        plen = sizeof(cfg->sta.password);
    }
    memcpy(cfg->sta.password, pass, plen);

    cfg->sta.threshold.authmode = (plen == 0u) ? WIFI_AUTH_OPEN : WIFI_AUTH_WPA_WPA2_PSK;
    cfg->sta.pmf_cfg.capable = true;
    cfg->sta.pmf_cfg.required = false;
}

static void fill_ap_config(wifi_config_t *cfg)
{
    memset(cfg, 0, sizeof(*cfg));
    size_t slen = strlen(s_ap_ssid);
    size_t plen = strlen(s_ap_password);
    memcpy(cfg->ap.ssid, s_ap_ssid, slen);
    cfg->ap.ssid_len = (uint8_t)slen;
    memcpy(cfg->ap.password, s_ap_password, plen);
    cfg->ap.channel = AP_CHANNEL;
    cfg->ap.max_connection = AP_MAX_CLIENTS;
    cfg->ap.authmode = WIFI_AUTH_WPA2_PSK;
    cfg->ap.pmf_cfg.required = false;
}

static void save_sta_creds_to_flash(const char *ssid, const char *pass)
{
    fill_sta_config(&s_wifi_cfg_work, ssid, pass);
    ESP_LOGI(TAG, "NVS write: saving Wi-Fi credentials for SSID '%s'", ssid);
    ESP_ERROR_CHECK(esp_wifi_set_storage(WIFI_STORAGE_FLASH));
    esp_err_t err = esp_wifi_set_config(WIFI_IF_STA, &s_wifi_cfg_work);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "esp_wifi_set_config(FLASH) failed: %s", esp_err_to_name(err));
    }
    ESP_ERROR_CHECK(esp_wifi_set_storage(WIFI_STORAGE_RAM));
}

static void erase_sta_creds_from_flash(void)
{
    memset(&s_wifi_cfg_work, 0, sizeof(s_wifi_cfg_work));
    ESP_LOGI(TAG, "NVS write: erasing Wi-Fi credentials");
    ESP_ERROR_CHECK(esp_wifi_set_storage(WIFI_STORAGE_FLASH));
    esp_err_t err = esp_wifi_set_config(WIFI_IF_STA, &s_wifi_cfg_work);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "esp_wifi_set_config(FLASH erase) failed: %s", esp_err_to_name(err));
    }
    ESP_ERROR_CHECK(esp_wifi_set_storage(WIFI_STORAGE_RAM));
}

static void start_softap_locked(void)
{
    fill_ap_config(&s_wifi_cfg_work);
    ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_APSTA));
    ESP_ERROR_CHECK(esp_wifi_set_config(WIFI_IF_AP, &s_wifi_cfg_work));
    if (!s_ap_active) {
        s_ap_active = true;
        uint32_t ip_be = inet_addr(AP_IP_STR);
        esp_err_t err = captive_dns_start(ip_be);
        if (err != ESP_OK) {
            ESP_LOGE(TAG, "captive_dns_start failed: %s", esp_err_to_name(err));
        }
        ESP_LOGI(TAG, "SoftAP active: SSID='%s' pass='%s' IP=%s", s_ap_ssid, s_ap_password, AP_IP_STR);
    }
}

static void stop_softap_locked(void)
{
    if (!s_ap_active) {
        return;
    }
    s_ap_active = false;
    captive_dns_stop();
    esp_err_t err = esp_wifi_set_mode(WIFI_MODE_STA);
    if (err != ESP_OK) {
        ESP_LOGW(TAG, "esp_wifi_set_mode(STA) failed: %s", esp_err_to_name(err));
    }
    ESP_LOGI(TAG, "SoftAP stopped");
}

static void disconnect_sta_cleanly(void)
{
    if (s_sta_connecting_now || s_state == WIFI_MGR_STATE_STA_CONNECTED) {
        s_ignore_disc_count++;
        s_sta_connecting_now = false;
        (void)esp_wifi_disconnect();
    }
}

static void initiate_sta_connect(const char *ssid, const char *pass)
{
    fill_sta_config(&s_wifi_cfg_work, ssid, pass);
    esp_err_t err = esp_wifi_set_config(WIFI_IF_STA, &s_wifi_cfg_work);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "esp_wifi_set_config(RAM) failed: %s", esp_err_to_name(err));
        return;
    }
    s_sta_connecting_now = true;
    err = esp_wifi_connect();
    if (err != ESP_OK) {
        s_sta_connecting_now = false;
        ESP_LOGW(TAG, "esp_wifi_connect failed: %s", esp_err_to_name(err));
    }
}

static bool is_auth_fail_reason(uint8_t reason)
{
    switch (reason) {
    case WIFI_REASON_AUTH_EXPIRE:
    case WIFI_REASON_AUTH_FAIL:
    case WIFI_REASON_ASSOC_EXPIRE:
    case WIFI_REASON_4WAY_HANDSHAKE_TIMEOUT:
    case WIFI_REASON_GROUP_KEY_UPDATE_TIMEOUT:
    case WIFI_REASON_HANDSHAKE_TIMEOUT:
    case WIFI_REASON_MIC_FAILURE:
    case WIFI_REASON_CONNECTION_FAIL:
    case WIFI_REASON_AKMP_INVALID:
    case WIFI_REASON_PAIRWISE_CIPHER_INVALID:
    case WIFI_REASON_GROUP_CIPHER_INVALID:
        return true;
    default:
        return false;
    }
}

static void finish_test_failure(wifi_mgr_test_result_t reason)
{
    stop_timer(s_test_timer);
    stop_timer(s_reconnect_timer);
    disconnect_sta_cleanly();

    s_test_result = reason;
    s_ip_str[0] = '\0';
    s_rssi = 0;

    ESP_LOGW(TAG, "credential test failed (result=%d), restoring %s", (int)reason,
             state_name(s_prev_state));

    if (s_prev_state == WIFI_MGR_STATE_APSTA_FALLBACK && s_has_creds) {
        s_state = WIFI_MGR_STATE_APSTA_FALLBACK;
        memcpy(s_active_ssid, s_saved_ssid, sizeof(s_active_ssid));
        memcpy(s_active_pass, s_saved_pass, sizeof(s_active_pass));
        s_backoff_s = BACKOFF_INIT_S;
        start_oneshot(s_reconnect_timer, (int64_t)s_backoff_s * 1000000LL);
    } else if ((s_prev_state == WIFI_MGR_STATE_STA_CONNECTED ||
                s_prev_state == WIFI_MGR_STATE_STA_CONNECTING) &&
               s_has_creds) {
        s_state = WIFI_MGR_STATE_STA_CONNECTING;
        memcpy(s_active_ssid, s_saved_ssid, sizeof(s_active_ssid));
        memcpy(s_active_pass, s_saved_pass, sizeof(s_active_pass));
        s_backoff_s = BACKOFF_INIT_S;
        start_oneshot(s_fallback_timer, FALLBACK_TIMEOUT_US);
        initiate_sta_connect(s_active_ssid, s_active_pass);
    } else {
        s_state = WIFI_MGR_STATE_AP_PROVISIONING;
        s_active_ssid[0] = '\0';
        s_active_pass[0] = '\0';
        if (!s_ap_active) {
            start_softap_locked();
        }
    }

    publish_status(NET_EVENT_STATE_CHANGED);
}

static void handle_boot_start(void)
{
    if (s_has_creds) {
        s_state = WIFI_MGR_STATE_STA_CONNECTING;
        memcpy(s_active_ssid, s_saved_ssid, sizeof(s_active_ssid));
        memcpy(s_active_pass, s_saved_pass, sizeof(s_active_pass));
        s_backoff_s = BACKOFF_INIT_S;

        fill_sta_config(&s_wifi_cfg_work, s_active_ssid, s_active_pass);
        ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_STA));
        ESP_ERROR_CHECK(esp_wifi_set_config(WIFI_IF_STA, &s_wifi_cfg_work));
        ESP_ERROR_CHECK(esp_wifi_start());
        start_oneshot(s_fallback_timer, FALLBACK_TIMEOUT_US);
        ESP_LOGI(TAG, "boot with saved creds '%s' -> STA_CONNECTING", s_active_ssid);
        publish_status(NET_EVENT_STATE_CHANGED);
    } else {
        s_state = WIFI_MGR_STATE_AP_PROVISIONING;
        s_active_ssid[0] = '\0';
        s_active_pass[0] = '\0';
        start_softap_locked();
        ESP_ERROR_CHECK(esp_wifi_start());
        start_oneshot(s_initial_scan_timer, INITIAL_SCAN_DELAY_US);
        ESP_LOGI(TAG, "boot with no creds -> AP_PROVISIONING");
        publish_status(NET_EVENT_STATE_CHANGED);
    }
}

static void handle_set_creds(const net_creds_cmd_t *cmd)
{
    if (s_state == WIFI_MGR_STATE_TESTING) {
        return;
    }

    stop_timer(s_reconnect_timer);
    stop_timer(s_fallback_timer);
    stop_timer(s_ap_off_timer);
    stop_timer(s_initial_scan_timer);

    if (s_scan_in_progress) {
        (void)esp_wifi_scan_stop();
        s_scan_in_progress = false;
        xEventGroupSetBits(s_scan_eg, SCAN_DONE_BIT);
    }

    s_prev_state = s_state;
    disconnect_sta_cleanly();

    s_state = WIFI_MGR_STATE_TESTING;
    s_test_result = WIFI_MGR_TEST_IN_PROGRESS;
    s_test_auth_fails = 0;
    s_test_no_ap_fails = 0;
    memcpy(s_active_ssid, cmd->ssid, sizeof(s_active_ssid));
    memcpy(s_active_pass, cmd->password, sizeof(s_active_pass));
    s_ip_str[0] = '\0';
    s_rssi = 0;

    ESP_LOGI(TAG, "testing credentials for SSID '%s' (prev=%s, ap=%d)", s_active_ssid,
             state_name(s_prev_state), s_ap_active ? 1 : 0);

    start_oneshot(s_test_timer, TEST_TIMEOUT_US);
    publish_status(NET_EVENT_STATE_CHANGED);
    initiate_sta_connect(s_active_ssid, s_active_pass);
}

static void handle_forget(void)
{
    stop_timer(s_reconnect_timer);
    stop_timer(s_fallback_timer);
    stop_timer(s_test_timer);
    stop_timer(s_ap_off_timer);
    stop_timer(s_initial_scan_timer);

    if (s_scan_in_progress) {
        (void)esp_wifi_scan_stop();
        s_scan_in_progress = false;
        xEventGroupSetBits(s_scan_eg, SCAN_DONE_BIT);
    }

    bool was_connected = (s_state == WIFI_MGR_STATE_STA_CONNECTED);
    disconnect_sta_cleanly();
    erase_sta_creds_from_flash();

    s_has_creds = false;
    s_saved_ssid[0] = '\0';
    s_saved_pass[0] = '\0';
    s_active_ssid[0] = '\0';
    s_active_pass[0] = '\0';
    s_ip_str[0] = '\0';
    s_rssi = 0;
    s_test_result = WIFI_MGR_TEST_IDLE;
    s_backoff_s = BACKOFF_INIT_S;
    s_state = WIFI_MGR_STATE_AP_PROVISIONING;

    start_softap_locked();
    start_oneshot(s_initial_scan_timer, INITIAL_SCAN_DELAY_US);

    ESP_LOGI(TAG, "credentials forgotten -> AP_PROVISIONING");
    publish_status(was_connected ? NET_EVENT_LOST_IP : NET_EVENT_STATE_CHANGED);
}

static void handle_reconnect(void)
{
    if (s_scan_in_progress) {
        return;
    }
    if (s_state == WIFI_MGR_STATE_STA_CONNECTING || s_state == WIFI_MGR_STATE_APSTA_FALLBACK) {
        ESP_LOGI(TAG, "retrying STA connect to '%s' (state=%s)", s_active_ssid, state_name(s_state));
        initiate_sta_connect(s_active_ssid, s_active_pass);
    } else if (s_state == WIFI_MGR_STATE_TESTING) {
        ESP_LOGI(TAG, "retrying credential test for '%s'", s_active_ssid);
        initiate_sta_connect(s_active_ssid, s_active_pass);
    }
}

static void handle_fallback(void)
{
    if (s_state != WIFI_MGR_STATE_STA_CONNECTING) {
        return;
    }
    ESP_LOGW(TAG, "not connected after 120 s -> APSTA_FALLBACK");
    s_state = WIFI_MGR_STATE_APSTA_FALLBACK;
    start_softap_locked();
    start_oneshot(s_initial_scan_timer, INITIAL_SCAN_DELAY_US);
    publish_status(NET_EVENT_STATE_CHANGED);
}

static void handle_ap_off(void)
{
    if (s_state == WIFI_MGR_STATE_STA_CONNECTED && s_ap_active) {
        stop_softap_locked();
        publish_status(NET_EVENT_STATE_CHANGED);
    }
}

static void handle_start_scan(void)
{
    if (s_scan_in_progress) {
        return;
    }
    if (s_state == WIFI_MGR_STATE_TESTING || s_state == WIFI_MGR_STATE_STA_CONNECTING) {
        xEventGroupSetBits(s_scan_eg, SCAN_DONE_BIT);
        return;
    }
    if (s_state == WIFI_MGR_STATE_APSTA_FALLBACK && s_sta_connecting_now) {
        /* STA is mid-association; return cached results rather than disturbing connect. */
        xEventGroupSetBits(s_scan_eg, SCAN_DONE_BIT);
        return;
    }

    if (s_state == WIFI_MGR_STATE_APSTA_FALLBACK) {
        stop_timer(s_reconnect_timer);
    }

    wifi_scan_config_t sc;
    memset(&sc, 0, sizeof(sc));
    sc.show_hidden = false;
    sc.scan_type = WIFI_SCAN_TYPE_ACTIVE;
    sc.scan_time.active.min = 0;
    sc.scan_time.active.max = 120;

    esp_err_t err = esp_wifi_scan_start(&sc, false);
    if (err != ESP_OK) {
        ESP_LOGW(TAG, "esp_wifi_scan_start failed: %s", esp_err_to_name(err));
        xEventGroupSetBits(s_scan_eg, SCAN_DONE_BIT);
        if (s_state == WIFI_MGR_STATE_APSTA_FALLBACK && !s_sta_connecting_now) {
            start_oneshot(s_reconnect_timer, (int64_t)s_backoff_s * 1000000LL);
        }
        return;
    }
    s_scan_in_progress = true;
}

static int cmp_scan_rssi_desc(const void *a, const void *b)
{
    const wifi_mgr_scan_entry_t *ea = (const wifi_mgr_scan_entry_t *)a;
    const wifi_mgr_scan_entry_t *eb = (const wifi_mgr_scan_entry_t *)b;
    if (eb->rssi != ea->rssi) {
        return (int)eb->rssi - (int)ea->rssi;
    }
    return strcmp(ea->ssid, eb->ssid);
}

static void handle_scan_done(void)
{
    s_scan_in_progress = false;

    uint16_t ap_num = 0;
    esp_err_t err = esp_wifi_scan_get_ap_num(&ap_num);
    if (err != ESP_OK) {
        xEventGroupSetBits(s_scan_eg, SCAN_DONE_BIT);
        return;
    }

    size_t unique_count = 0;

    if (ap_num > 0u) {
        uint16_t fetch_n = ap_num > 32u ? 32u : ap_num;
        wifi_ap_record_t *recs = calloc(fetch_n, sizeof(wifi_ap_record_t));
        if (recs != NULL) {
            if (esp_wifi_scan_get_ap_records(&fetch_n, recs) == ESP_OK) {
                for (uint16_t i = 0; i < fetch_n; i++) {
                    if (recs[i].ssid[0] == '\0') {
                        continue; /* skip hidden SSIDs; user can type manually */
                    }
                    char ssid[33];
                    memcpy(ssid, recs[i].ssid, 32u);
                    ssid[32] = '\0';

                    bool found = false;
                    for (size_t j = 0; j < unique_count; j++) {
                        if (strcmp(s_scan_work[j].ssid, ssid) == 0) {
                            if (recs[i].rssi > s_scan_work[j].rssi) {
                                s_scan_work[j].rssi = recs[i].rssi;
                                s_scan_work[j].auth = (recs[i].authmode != WIFI_AUTH_OPEN);
                            }
                            found = true;
                            break;
                        }
                    }
                    if (!found && unique_count < WIFI_MGR_SCAN_MAX) {
                        memcpy(s_scan_work[unique_count].ssid, ssid,
                               sizeof(s_scan_work[unique_count].ssid));
                        s_scan_work[unique_count].rssi = recs[i].rssi;
                        s_scan_work[unique_count].auth = (recs[i].authmode != WIFI_AUTH_OPEN);
                        unique_count++;
                    }
                }
            }
            free(recs);
        }
    }

    if (unique_count > 1u) {
        qsort(s_scan_work, unique_count, sizeof(s_scan_work[0]), cmp_scan_rssi_desc);
    }

    xSemaphoreTake(s_mutex, portMAX_DELAY);
    s_scan_count = unique_count;
    if (unique_count > 0u) {
        memcpy(s_scan_cache, s_scan_work, unique_count * sizeof(s_scan_work[0]));
    }
    s_scan_time_us = esp_timer_get_time();
    xSemaphoreGive(s_mutex);

    ESP_LOGI(TAG, "scan complete: %u unique SSIDs", (unsigned)unique_count);
    xEventGroupSetBits(s_scan_eg, SCAN_DONE_BIT);

    if (s_state == WIFI_MGR_STATE_APSTA_FALLBACK && !s_sta_connecting_now) {
        start_oneshot(s_reconnect_timer, (int64_t)s_backoff_s * 1000000LL);
    }
}

static void on_net_internal_event(void *arg, esp_event_base_t base, int32_t id, void *data)
{
    (void)arg;
    (void)base;
    switch ((net_internal_cmd_t)id) {
    case NET_CMD_BOOT_START:
        handle_boot_start();
        break;
    case NET_CMD_SET_CREDS:
        handle_set_creds((const net_creds_cmd_t *)data);
        break;
    case NET_CMD_FORGET:
        handle_forget();
        break;
    case NET_CMD_RECONNECT:
        handle_reconnect();
        break;
    case NET_CMD_FALLBACK:
        handle_fallback();
        break;
    case NET_CMD_TEST_TIMEOUT:
        if (s_state == WIFI_MGR_STATE_TESTING) {
            finish_test_failure(WIFI_MGR_TEST_FAIL_TIMEOUT);
        }
        break;
    case NET_CMD_AP_OFF:
        handle_ap_off();
        break;
    case NET_CMD_START_SCAN:
        handle_start_scan();
        break;
    default:
        break;
    }
}

static void on_wifi_event(void *arg, esp_event_base_t base, int32_t id, void *data)
{
    (void)arg;
    (void)base;
    if (id == WIFI_EVENT_STA_START) {
        if (s_state == WIFI_MGR_STATE_STA_CONNECTING && s_has_creds) {
            initiate_sta_connect(s_active_ssid, s_active_pass);
        }
        return;
    }

    if (id == WIFI_EVENT_SCAN_DONE) {
        handle_scan_done();
        return;
    }

    if (id == WIFI_EVENT_STA_DISCONNECTED) {
        const wifi_event_sta_disconnected_t *disc = (const wifi_event_sta_disconnected_t *)data;
        s_sta_connecting_now = false;

        if ((disc->reason == WIFI_REASON_ASSOC_LEAVE || disc->reason == WIFI_REASON_AUTH_LEAVE) &&
            s_ignore_disc_count > 0) {
            s_ignore_disc_count--;
            return;
        }

        if (s_state == WIFI_MGR_STATE_AP_PROVISIONING) {
            return;
        }

        if (s_state == WIFI_MGR_STATE_TESTING) {
            ESP_LOGW(TAG, "test disconnect (reason=%u)", (unsigned)disc->reason);
            if (is_auth_fail_reason(disc->reason)) {
                s_test_auth_fails++;
                if (s_test_auth_fails >= 2u) {
                    finish_test_failure(WIFI_MGR_TEST_FAIL_AUTH);
                    return;
                }
            } else if (disc->reason == WIFI_REASON_NO_AP_FOUND) {
                s_test_no_ap_fails++;
                if (s_test_no_ap_fails >= 2u) {
                    finish_test_failure(WIFI_MGR_TEST_FAIL_NO_AP);
                    return;
                }
            }
            start_oneshot(s_reconnect_timer, TEST_RETRY_DELAY_US);
            return;
        }

        if (s_state == WIFI_MGR_STATE_STA_CONNECTED) {
            ESP_LOGW(TAG, "STA disconnected from '%s' (reason=%u) -> STA_CONNECTING",
                     s_active_ssid, (unsigned)disc->reason);
            stop_timer(s_ap_off_timer);
            s_state = WIFI_MGR_STATE_STA_CONNECTING;
            s_ip_str[0] = '\0';
            s_rssi = 0;
            s_backoff_s = BACKOFF_INIT_S;
            start_oneshot(s_fallback_timer, FALLBACK_TIMEOUT_US);
            start_oneshot(s_reconnect_timer, (int64_t)s_backoff_s * 1000000LL);
            publish_status(NET_EVENT_LOST_IP);
            return;
        }

        if (s_state == WIFI_MGR_STATE_STA_CONNECTING || s_state == WIFI_MGR_STATE_APSTA_FALLBACK) {
            uint32_t wait_s = s_backoff_s;
            s_backoff_s = (s_backoff_s * 2u > BACKOFF_MAX_S) ? BACKOFF_MAX_S : s_backoff_s * 2u;
            ESP_LOGW(TAG, "STA connect failed (reason=%u), retry in %" PRIu32 " s (state=%s)",
                     (unsigned)disc->reason, wait_s, state_name(s_state));
            if (!s_scan_in_progress) {
                start_oneshot(s_reconnect_timer, (int64_t)wait_s * 1000000LL);
            }
            return;
        }
    }
}

static void on_ip_event(void *arg, esp_event_base_t base, int32_t id, void *data)
{
    (void)arg;
    (void)base;
    if (id != IP_EVENT_STA_GOT_IP) {
        return;
    }

    const ip_event_got_ip_t *ev = (const ip_event_got_ip_t *)data;
    s_sta_connecting_now = false;
    stop_timer(s_reconnect_timer);
    stop_timer(s_fallback_timer);
    stop_timer(s_test_timer);
    s_backoff_s = BACKOFF_INIT_S;

    snprintf(s_ip_str, sizeof(s_ip_str), IPSTR, IP2STR(&ev->ip_info.ip));
    wifi_ap_record_t ap_info;
    if (esp_wifi_sta_get_ap_info(&ap_info) == ESP_OK) {
        s_rssi = ap_info.rssi;
    } else {
        s_rssi = 0;
    }

    if (s_state == WIFI_MGR_STATE_TESTING) {
        memcpy(s_saved_ssid, s_active_ssid, sizeof(s_saved_ssid));
        memcpy(s_saved_pass, s_active_pass, sizeof(s_saved_pass));
        s_has_creds = true;
        save_sta_creds_to_flash(s_saved_ssid, s_saved_pass);
        s_test_result = WIFI_MGR_TEST_SUCCESS;
    }

    s_state = WIFI_MGR_STATE_STA_CONNECTED;
    ESP_LOGI(TAG, "STA connected to '%s', IP=%s, RSSI=%d dBm", s_active_ssid, s_ip_str, (int)s_rssi);

    if (s_ap_active) {
        ESP_LOGI(TAG, "scheduling SoftAP shutdown in 30 s");
        start_oneshot(s_ap_off_timer, AP_OFF_DELAY_US);
    }

    publish_status(NET_EVENT_GOT_IP);
}

static esp_timer_handle_t make_cmd_timer(const char *name, net_internal_cmd_t cmd)
{
    esp_timer_handle_t h = NULL;
    esp_timer_create_args_t args = {
        .callback = timer_post_cb,
        .arg = (void *)(intptr_t)cmd,
        .dispatch_method = ESP_TIMER_TASK,
        .name = name,
    };
    ESP_ERROR_CHECK(esp_timer_create(&args, &h));
    return h;
}

esp_err_t wifi_mgr_start(void)
{
    if (s_started) {
        return ESP_OK;
    }

    s_mutex = xSemaphoreCreateMutexStatic(&s_mutex_buf);
    s_scan_eg = xEventGroupCreateStatic(&s_scan_eg_buf);

    s_netif_sta = esp_netif_create_default_wifi_sta();
    s_netif_ap = esp_netif_create_default_wifi_ap();
    if (s_netif_sta == NULL || s_netif_ap == NULL) {
        return ESP_ERR_NO_MEM;
    }

    wifi_init_config_t init_cfg = WIFI_INIT_CONFIG_DEFAULT();
    ESP_ERROR_CHECK(esp_wifi_init(&init_cfg));

    /* Read persisted STA config loaded from FLASH (0 NVS writes), then switch runtime to RAM (R1). */
    wifi_config_t loaded;
    memset(&loaded, 0, sizeof(loaded));
    if (esp_wifi_get_config(WIFI_IF_STA, &loaded) == ESP_OK && loaded.sta.ssid[0] != '\0') {
        memcpy(s_saved_ssid, loaded.sta.ssid, 32u);
        s_saved_ssid[32] = '\0';
        memcpy(s_saved_pass, loaded.sta.password, 63u);
        s_saved_pass[63] = '\0';
        s_has_creds = true;
    } else {
        s_has_creds = false;
    }
    ESP_ERROR_CHECK(esp_wifi_set_storage(WIFI_STORAGE_RAM));

    derive_ap_identity();

    s_reconnect_timer = make_cmd_timer("wifi_reconn", NET_CMD_RECONNECT);
    s_fallback_timer = make_cmd_timer("wifi_fallback", NET_CMD_FALLBACK);
    s_test_timer = make_cmd_timer("wifi_test", NET_CMD_TEST_TIMEOUT);
    s_ap_off_timer = make_cmd_timer("wifi_ap_off", NET_CMD_AP_OFF);
    s_initial_scan_timer = make_cmd_timer("wifi_init_scan", NET_CMD_START_SCAN);

    ESP_ERROR_CHECK(esp_event_handler_register(NET_INTERNAL_EVENT, ESP_EVENT_ANY_ID,
                                               on_net_internal_event, NULL));
    ESP_ERROR_CHECK(esp_event_handler_register(WIFI_EVENT, ESP_EVENT_ANY_ID, on_wifi_event, NULL));
    ESP_ERROR_CHECK(esp_event_handler_register(IP_EVENT, IP_EVENT_STA_GOT_IP, on_ip_event, NULL));

    s_state = s_has_creds ? WIFI_MGR_STATE_STA_CONNECTING : WIFI_MGR_STATE_AP_PROVISIONING;
    if (s_has_creds) {
        memcpy(s_active_ssid, s_saved_ssid, sizeof(s_active_ssid));
    }
    publish_status(0);

    s_started = true;
    ESP_ERROR_CHECK(esp_event_post(NET_INTERNAL_EVENT, NET_CMD_BOOT_START, NULL, 0, 0));
    return ESP_OK;
}

void wifi_mgr_get_status(wifi_mgr_status_t *out)
{
    if (out == NULL || s_mutex == NULL) {
        return;
    }
    xSemaphoreTake(s_mutex, portMAX_DELAY);
    *out = s_pub_status;
    xSemaphoreGive(s_mutex);
}

esp_err_t wifi_mgr_set_credentials(const char *ssid, const char *password)
{
    if (!s_started || ssid == NULL) {
        return ESP_ERR_INVALID_ARG;
    }
    size_t slen = strlen(ssid);
    if (slen == 0u || slen > 32u) {
        return ESP_ERR_INVALID_ARG;
    }
    const char *pw = (password != NULL) ? password : "";
    size_t plen = strlen(pw);
    if (plen != 0u && (plen < 8u || plen > 63u)) {
        return ESP_ERR_INVALID_ARG;
    }

    xSemaphoreTake(s_mutex, portMAX_DELAY);
    bool busy = (s_pub_status.state == WIFI_MGR_STATE_TESTING);
    xSemaphoreGive(s_mutex);
    if (busy) {
        return ESP_ERR_INVALID_STATE;
    }

    net_creds_cmd_t cmd;
    memset(&cmd, 0, sizeof(cmd));
    memcpy(cmd.ssid, ssid, slen);
    memcpy(cmd.password, pw, plen);
    return esp_event_post(NET_INTERNAL_EVENT, NET_CMD_SET_CREDS, &cmd, sizeof(cmd), 0);
}

esp_err_t wifi_mgr_forget(void)
{
    if (!s_started) {
        return ESP_ERR_INVALID_STATE;
    }
    return esp_event_post(NET_INTERNAL_EVENT, NET_CMD_FORGET, NULL, 0, 0);
}

esp_err_t wifi_mgr_scan(wifi_mgr_scan_entry_t *out, size_t max_entries, size_t *out_count,
                        bool force_refresh)
{
    if (!s_started || out == NULL || out_count == NULL) {
        return ESP_ERR_INVALID_ARG;
    }

    int64_t now = esp_timer_get_time();
    xSemaphoreTake(s_mutex, portMAX_DELAY);
    bool can_use_cache = (!force_refresh && s_scan_time_us > 0 && (now - s_scan_time_us) < SCAN_CACHE_TTL_US);
    bool state_busy = (s_pub_status.state == WIFI_MGR_STATE_TESTING ||
                       s_pub_status.state == WIFI_MGR_STATE_STA_CONNECTING);
    xSemaphoreGive(s_mutex);

    if (!can_use_cache && !state_busy) {
        xEventGroupClearBits(s_scan_eg, SCAN_DONE_BIT);
        if (esp_event_post(NET_INTERNAL_EVENT, NET_CMD_START_SCAN, NULL, 0, 0) == ESP_OK) {
            (void)xEventGroupWaitBits(s_scan_eg, SCAN_DONE_BIT, pdFALSE, pdTRUE,
                                      pdMS_TO_TICKS(SCAN_WAIT_TIMEOUT_MS));
        }
    }

    xSemaphoreTake(s_mutex, portMAX_DELAY);
    size_t n = (s_scan_count < max_entries) ? s_scan_count : max_entries;
    if (n > 0u) {
        memcpy(out, s_scan_cache, n * sizeof(out[0]));
    }
    *out_count = n;
    xSemaphoreGive(s_mutex);
    return ESP_OK;
}
