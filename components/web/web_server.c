/*
 * Minimal embedded HTTP server for captive-portal Wi-Fi provisioning & status (Core 0, no LVGL).
 * Contract: specs/007-wifi-provisioning/contracts/net-web-api.md §3–§4
 * Shapes follow docs/design/technical-spec.md §4.5 so Slice 08 extends without breaking clients.
 */
#include "web_server.h"

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "cJSON.h"
#include "esp_app_desc.h"
#include "esp_http_server.h"
#include "esp_log.h"

#include "brew_model.h"
#include "brew_timer.h"
#include "settings.h"
#include "time_sync.h"
#include "wifi_mgr.h"

static const char *TAG = "web";

#define MAX_REQ_BODY_LEN  1024
#define PORTAL_URL        "http://192.168.4.1/"
#define HTTPD_CORE_ID     0
#define HTTPD_STACK_SIZE  6144

extern const char provision_html_start[] asm("_binary_provision_html_start");
extern const char provision_html_end[] asm("_binary_provision_html_end");

static httpd_handle_t s_server;

static const char *wifi_state_str(wifi_mgr_state_t st)
{
    switch (st) {
    case WIFI_MGR_STATE_AP_PROVISIONING:
        return "ap";
    case WIFI_MGR_STATE_STA_CONNECTING:
        return "connecting";
    case WIFI_MGR_STATE_STA_CONNECTED:
        return "connected";
    case WIFI_MGR_STATE_APSTA_FALLBACK:
        return "fallback";
    case WIFI_MGR_STATE_TESTING:
        return "testing";
    default:
        return "ap";
    }
}

static const char *wifi_test_str(wifi_mgr_test_result_t tr)
{
    switch (tr) {
    case WIFI_MGR_TEST_IN_PROGRESS:
        return "testing";
    case WIFI_MGR_TEST_SUCCESS:
        return "success";
    case WIFI_MGR_TEST_FAIL_AUTH:
        return "fail_auth";
    case WIFI_MGR_TEST_FAIL_NO_AP:
        return "fail_no_ap";
    case WIFI_MGR_TEST_FAIL_TIMEOUT:
        return "fail_timeout";
    default:
        return "idle";
    }
}

static const char *wifi_error_str(wifi_mgr_test_result_t tr)
{
    switch (tr) {
    case WIFI_MGR_TEST_FAIL_AUTH:
        return "Şifre hatalı veya kimlik doğrulama reddedildi.";
    case WIFI_MGR_TEST_FAIL_NO_AP:
        return "Belirtilen Wi-Fi ağı bulunamadı.";
    case WIFI_MGR_TEST_FAIL_TIMEOUT:
        return "20 saniye içinde IP adresi alınamadı. Şifreyi kontrol edin.";
    default:
        return "";
    }
}

static esp_err_t send_json(httpd_req_t *req, const char *status, const char *json)
{
    httpd_resp_set_status(req, status);
    httpd_resp_set_type(req, "application/json; charset=utf-8");
    httpd_resp_set_hdr(req, "Cache-Control", "no-store");
    return httpd_resp_send(req, json, HTTPD_RESP_USE_STRLEN);
}

static esp_err_t send_json_error(httpd_req_t *req, const char *status, const char *msg)
{
    cJSON *root = cJSON_CreateObject();
    if (root == NULL) {
        return httpd_resp_send_500(req);
    }
    cJSON_AddStringToObject(root, "error", msg);
    char *body = cJSON_PrintUnformatted(root);
    cJSON_Delete(root);
    if (body == NULL) {
        return httpd_resp_send_500(req);
    }
    esp_err_t err = send_json(req, status, body);
    cJSON_free(body);
    return err;
}

static esp_err_t send_captive_redirect(httpd_req_t *req)
{
    httpd_resp_set_status(req, "302 Found");
    httpd_resp_set_hdr(req, "Location", PORTAL_URL);
    httpd_resp_set_hdr(req, "Cache-Control", "no-store");
    return httpd_resp_send(req, NULL, 0);
}

static esp_err_t handle_root_get(httpd_req_t *req)
{
    size_t len = (size_t)(provision_html_end - provision_html_start);
    if (len > 0u && provision_html_start[len - 1u] == '\0') {
        len--;
    }
    httpd_resp_set_type(req, "text/html; charset=utf-8");
    httpd_resp_set_hdr(req, "Cache-Control", "no-store");
    return httpd_resp_send(req, provision_html_start, (ssize_t)len);
}

static esp_err_t handle_captive_probe(httpd_req_t *req)
{
    wifi_mgr_status_t st;
    wifi_mgr_get_status(&st);
    if (st.ap_active) {
        return send_captive_redirect(req);
    }
    httpd_resp_send_err(req, HTTPD_404_NOT_FOUND, "Not found");
    return ESP_OK;
}

static esp_err_t handle_404_error(httpd_req_t *req, httpd_err_code_t err)
{
    (void)err;
    wifi_mgr_status_t st;
    wifi_mgr_get_status(&st);
    if (st.ap_active && strncmp(req->uri, "/api/", 5) != 0) {
        return send_captive_redirect(req);
    }
    return send_json_error(req, "404 Not Found", "Bulunamadı");
}

static esp_err_t handle_status_get(httpd_req_t *req)
{
    wifi_mgr_status_t st;
    wifi_mgr_get_status(&st);

    brew_thresholds_t thr;
    settings_get_thresholds(&thr);
    bool running = brew_timer_running();
    uint32_t elapsed_s = running ? brew_timer_elapsed_s() : 0u;
    brew_state_t bstate = brew_state_for(running, elapsed_s, &thr);

    const esp_app_desc_t *app = esp_app_get_description();

    cJSON *root = cJSON_CreateObject();
    if (root == NULL) {
        return httpd_resp_send_500(req);
    }

    cJSON_AddStringToObject(root, "fw", app ? app->version : "0.0.0");
    cJSON_AddStringToObject(root, "ip", st.ip);
    cJSON_AddStringToObject(root, "wifi", wifi_state_str(st.state));
    cJSON_AddStringToObject(root, "ssid", st.ssid);
    cJSON_AddNumberToObject(root, "rssi", st.rssi);
    cJSON_AddBoolToObject(root, "ap_active", st.ap_active);
    cJSON_AddStringToObject(root, "ap_ssid", st.ap_ssid);
    cJSON_AddStringToObject(root, "wifi_test", wifi_test_str(st.test_result));
    cJSON_AddStringToObject(root, "wifi_error", wifi_error_str(st.test_result));
    bool time_synced = time_sync_is_valid();
    cJSON_AddBoolToObject(root, "time_synced", time_synced);
    if (time_synced) {
        time_t now = time(NULL);
        struct tm lt;
        localtime_r(&now, &lt);
        char iso[24];
        char tz_raw[8];
        strftime(iso, sizeof(iso), "%Y-%m-%dT%H:%M:%S", &lt);
        strftime(tz_raw, sizeof(tz_raw), "%z", &lt);
        char full[36];
        if (strlen(tz_raw) == 5u) {
            snprintf(full, sizeof(full), "%s%.3s:%.2s", iso, tz_raw, tz_raw + 3);
        } else {
            snprintf(full, sizeof(full), "%sZ", iso);
        }
        cJSON_AddStringToObject(root, "now", full);
    } else {
        cJSON_AddNullToObject(root, "now");
    }

    cJSON *brew = cJSON_CreateObject();
    if (brew != NULL) {
        cJSON_AddBoolToObject(brew, "running", running);
        cJSON_AddNumberToObject(brew, "elapsed_s", (double)elapsed_s);
        cJSON_AddStringToObject(brew, "state", brew_state_name(bstate));
        cJSON_AddItemToObject(root, "brew", brew);
    }

    char *body = cJSON_PrintUnformatted(root);
    cJSON_Delete(root);
    if (body == NULL) {
        return httpd_resp_send_500(req);
    }

    esp_err_t res = send_json(req, "200 OK", body);
    cJSON_free(body);
    return res;
}

static esp_err_t handle_wifi_scan_get(httpd_req_t *req)
{
    bool force_refresh = false;
    char query[64];
    if (httpd_req_get_url_query_str(req, query, sizeof(query)) == ESP_OK) {
        char val[8];
        if (httpd_query_key_value(query, "refresh", val, sizeof(val)) == ESP_OK && val[0] == '1') {
            force_refresh = true;
        }
    }

    wifi_mgr_scan_entry_t entries[WIFI_MGR_SCAN_MAX];
    size_t count = 0;
    (void)wifi_mgr_scan(entries, WIFI_MGR_SCAN_MAX, &count, force_refresh);

    cJSON *arr = cJSON_CreateArray();
    if (arr == NULL) {
        return httpd_resp_send_500(req);
    }
    for (size_t i = 0; i < count; i++) {
        cJSON *item = cJSON_CreateObject();
        if (item == NULL) {
            continue;
        }
        cJSON_AddStringToObject(item, "ssid", entries[i].ssid);
        cJSON_AddNumberToObject(item, "rssi", entries[i].rssi);
        cJSON_AddBoolToObject(item, "auth", entries[i].auth);
        cJSON_AddItemToArray(arr, item);
    }

    char *body = cJSON_PrintUnformatted(arr);
    cJSON_Delete(arr);
    if (body == NULL) {
        return httpd_resp_send_500(req);
    }

    esp_err_t res = send_json(req, "200 OK", body);
    cJSON_free(body);
    return res;
}

static esp_err_t read_request_body(httpd_req_t *req, char *buf, size_t cap)
{
    if (req->content_len == 0u || req->content_len >= cap) {
        return ESP_ERR_INVALID_SIZE;
    }
    size_t received = 0;
    while (received < req->content_len) {
        int r = httpd_req_recv(req, buf + received, req->content_len - received);
        if (r <= 0) {
            if (r == HTTPD_SOCK_ERR_TIMEOUT) {
                continue;
            }
            return ESP_FAIL;
        }
        received += (size_t)r;
    }
    buf[received] = '\0';
    return ESP_OK;
}

static esp_err_t handle_wifi_post(httpd_req_t *req)
{
    char body[MAX_REQ_BODY_LEN + 1];
    esp_err_t err = read_request_body(req, body, sizeof(body));
    if (err == ESP_ERR_INVALID_SIZE) {
        return send_json_error(req, "400 Bad Request", "İstek çok büyük veya boş.");
    }
    if (err != ESP_OK) {
        return send_json_error(req, "400 Bad Request", "İstek okunamadı.");
    }

    cJSON *root = cJSON_Parse(body);
    if (root == NULL || !cJSON_IsObject(root)) {
        cJSON_Delete(root);
        return send_json_error(req, "400 Bad Request", "Geçersiz JSON.");
    }

    const cJSON *j_ssid = cJSON_GetObjectItemCaseSensitive(root, "ssid");
    const cJSON *j_pw = cJSON_GetObjectItemCaseSensitive(root, "password");

    if (!cJSON_IsString(j_ssid) || j_ssid->valuestring == NULL) {
        cJSON_Delete(root);
        return send_json_error(req, "400 Bad Request", "Ağ adı (SSID) gereklidir.");
    }

    const char *ssid = j_ssid->valuestring;
    size_t slen = strlen(ssid);
    if (slen == 0u || slen > 32u) {
        cJSON_Delete(root);
        return send_json_error(req, "400 Bad Request", "Ağ adı 1–32 karakter olmalıdır.");
    }

    const char *pw = "";
    if (j_pw != NULL && !cJSON_IsNull(j_pw)) {
        if (!cJSON_IsString(j_pw) || j_pw->valuestring == NULL) {
            cJSON_Delete(root);
            return send_json_error(req, "400 Bad Request", "Geçersiz şifre alanı.");
        }
        pw = j_pw->valuestring;
    }
    size_t plen = strlen(pw);
    if (plen != 0u && (plen < 8u || plen > 63u)) {
        cJSON_Delete(root);
        return send_json_error(req, "400 Bad Request", "Şifre boş veya 8–63 karakter olmalıdır.");
    }

    esp_err_t res = wifi_mgr_set_credentials(ssid, pw);
    cJSON_Delete(root);

    if (res == ESP_ERR_INVALID_STATE) {
        return send_json_error(req, "409 Conflict", "Bağlantı testi zaten sürüyor.");
    }
    if (res != ESP_OK) {
        return send_json_error(req, "400 Bad Request", "Bağlantı başlatılamadı.");
    }

    return send_json(req, "202 Accepted", "{\"status\":\"connecting\"}");
}

static esp_err_t handle_wifi_forget_post(httpd_req_t *req)
{
    esp_err_t err = wifi_mgr_forget();
    if (err != ESP_OK) {
        return send_json_error(req, "500 Internal Server Error", "Ağ silinemedi.");
    }
    return send_json(req, "200 OK", "{\"ok\":true}");
}

esp_err_t web_server_start(void)
{
    if (s_server != NULL) {
        return ESP_OK;
    }

    httpd_config_t cfg = HTTPD_DEFAULT_CONFIG();
    cfg.core_id = HTTPD_CORE_ID;
    cfg.stack_size = HTTPD_STACK_SIZE;
    cfg.max_uri_handlers = 14;
    cfg.lru_purge_enable = true;

    esp_err_t err = httpd_start(&s_server, &cfg);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "httpd_start failed: %s", esp_err_to_name(err));
        return err;
    }

    static const httpd_uri_t uris[] = {
        { .uri = "/", .method = HTTP_GET, .handler = handle_root_get },
        { .uri = "/api/status", .method = HTTP_GET, .handler = handle_status_get },
        { .uri = "/api/wifi/scan", .method = HTTP_GET, .handler = handle_wifi_scan_get },
        { .uri = "/api/wifi", .method = HTTP_POST, .handler = handle_wifi_post },
        { .uri = "/api/wifi/forget", .method = HTTP_POST, .handler = handle_wifi_forget_post },
        { .uri = "/generate_204", .method = HTTP_GET, .handler = handle_captive_probe },
        { .uri = "/gen_204", .method = HTTP_GET, .handler = handle_captive_probe },
        { .uri = "/hotspot-detect.html", .method = HTTP_GET, .handler = handle_captive_probe },
        { .uri = "/library/test/success.html", .method = HTTP_GET, .handler = handle_captive_probe },
        { .uri = "/connecttest.txt", .method = HTTP_GET, .handler = handle_captive_probe },
        { .uri = "/ncsi.txt", .method = HTTP_GET, .handler = handle_captive_probe },
        { .uri = "/canonical.html", .method = HTTP_GET, .handler = handle_captive_probe },
    };

    for (size_t i = 0; i < sizeof(uris) / sizeof(uris[0]); i++) {
        ESP_ERROR_CHECK(httpd_register_uri_handler(s_server, &uris[i]));
    }
    ESP_ERROR_CHECK(httpd_register_err_handler(s_server, HTTPD_404_NOT_FOUND, handle_404_error));

    ESP_LOGI(TAG, "HTTP server started on port %u (core %d)", (unsigned)cfg.server_port,
             (int)cfg.core_id);
    return ESP_OK;
}

void web_server_stop(void)
{
    if (s_server != NULL) {
        httpd_stop(s_server);
        s_server = NULL;
        ESP_LOGI(TAG, "HTTP server stopped");
    }
}
