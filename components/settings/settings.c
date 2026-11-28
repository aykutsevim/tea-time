/*
 * NVS-backed device settings (namespace "teatimer", default nvs partition).
 * Rules (constitution III, V): thread-safe with mutex, zero NVS writes on load/read,
 * every NVS write committed atomically and logged, events posted outside mutex.
 */
#include "settings.h"

#include <inttypes.h>
#include <string.h>

#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"
#include "nvs.h"

static const char *TAG = "settings";

ESP_EVENT_DEFINE_BASE(SETTINGS_EVENT);

#define SETTINGS_NS     "teatimer"
#define KEY_CFG_VER     "cfg_ver"
#define KEY_T_FRESH     "t_fresh"
#define KEY_T_PERFECT   "t_perfect"
#define KEY_T_OVER      "t_over"
#define KEY_T_SPOILED   "t_spoiled"
#define KEY_SND_EN      "snd_en"
#define KEY_QUIET_FROM  "quiet_from"
#define KEY_QUIET_TO    "quiet_to"
#define KEY_TZ          "tz"
#define KEY_BREW_START  "brew_start"
#define MINUTES_PER_DAY 1440u

static StaticSemaphore_t s_mutex_buf;
static SemaphoreHandle_t s_mutex;

static brew_thresholds_t s_thresholds = BREW_THRESHOLDS_DEFAULT_INIT;
static bool s_sound_enabled = true;
static settings_quiet_hours_t s_quiet = { .enabled = false, .from_min = 0u, .to_min = 0u };
static char s_tz[SETTINGS_TZ_MAX_LEN] = SETTINGS_TZ_DEFAULT;
static int64_t s_brew_start = 0;

static void lock(void)
{
    if (s_mutex != NULL) {
        xSemaphoreTake(s_mutex, portMAX_DELAY);
    }
}

static void unlock(void)
{
    if (s_mutex != NULL) {
        xSemaphoreGive(s_mutex);
    }
}

esp_err_t settings_load(void)
{
    if (s_mutex == NULL) {
        s_mutex = xSemaphoreCreateMutexStatic(&s_mutex_buf);
    }

    brew_thresholds_t thr = BREW_THRESHOLDS_DEFAULT;
    bool snd = true;
    settings_quiet_hours_t quiet = { .enabled = false, .from_min = 0u, .to_min = 0u };
    char tz[SETTINGS_TZ_MAX_LEN] = SETTINGS_TZ_DEFAULT;
    int64_t brew_start = 0;

    nvs_handle_t h = 0;
    esp_err_t err = nvs_open(SETTINGS_NS, NVS_READONLY, &h);
    if (err == ESP_ERR_NVS_NOT_FOUND) {
        ESP_LOGI(TAG, "no saved settings in NVS, using defaults (0 writes)");
    } else if (err != ESP_OK) {
        ESP_LOGW(TAG, "nvs_open read-only failed (%s), using defaults", esp_err_to_name(err));
    } else {
        uint8_t ver = 0;
        err = nvs_get_u8(h, KEY_CFG_VER, &ver);
        if (err != ESP_OK || ver != SETTINGS_CFG_VER) {
            ESP_LOGW(TAG, "cfg_ver missing or mismatch (err=%s, ver=%u), using defaults",
                     esp_err_to_name(err), (unsigned)ver);
        } else {
            brew_thresholds_t tmp = { 0 };
            esp_err_t e1 = nvs_get_u32(h, KEY_T_FRESH, &tmp.t_fresh_s);
            esp_err_t e2 = nvs_get_u32(h, KEY_T_PERFECT, &tmp.t_perfect_s);
            esp_err_t e3 = nvs_get_u32(h, KEY_T_OVER, &tmp.t_over_s);
            esp_err_t e4 = nvs_get_u32(h, KEY_T_SPOILED, &tmp.t_spoiled_s);

            if (e1 == ESP_OK && e2 == ESP_OK && e3 == ESP_OK && e4 == ESP_OK) {
                if (brew_thresholds_valid(&tmp)) {
                    thr = tmp;
                } else {
                    ESP_LOGW(TAG, "stored thresholds invalid (check %d), using defaults",
                             (int)brew_thresholds_check(&tmp));
                }
            } else if (!(e1 == ESP_ERR_NVS_NOT_FOUND && e2 == ESP_ERR_NVS_NOT_FOUND &&
                         e3 == ESP_ERR_NVS_NOT_FOUND && e4 == ESP_ERR_NVS_NOT_FOUND)) {
                ESP_LOGW(TAG, "incomplete or unreadable stored thresholds, using defaults");
            }

            uint8_t snd_raw = 0;
            esp_err_t es = nvs_get_u8(h, KEY_SND_EN, &snd_raw);
            if (es == ESP_OK) {
                if (snd_raw <= 1u) {
                    snd = (snd_raw != 0u);
                } else {
                    ESP_LOGW(TAG, "invalid stored snd_en=%u, using default (on)", (unsigned)snd_raw);
                }
            } else if (es != ESP_ERR_NVS_NOT_FOUND) {
                ESP_LOGW(TAG, "nvs_get_u8(%s) failed (%s), using default (on)",
                         KEY_SND_EN, esp_err_to_name(es));
            }

            uint16_t qfrom = 0u;
            uint16_t qto = 0u;
            esp_err_t eq1 = nvs_get_u16(h, KEY_QUIET_FROM, &qfrom);
            esp_err_t eq2 = nvs_get_u16(h, KEY_QUIET_TO, &qto);
            if (eq1 == ESP_OK && eq2 == ESP_OK) {
                if (qfrom < MINUTES_PER_DAY && qto < MINUTES_PER_DAY && qfrom != qto) {
                    quiet.enabled = true;
                    quiet.from_min = qfrom;
                    quiet.to_min = qto;
                } else {
                    ESP_LOGW(TAG, "invalid stored quiet hours (%u..%u), using default (off)",
                             (unsigned)qfrom, (unsigned)qto);
                }
            } else if (!(eq1 == ESP_ERR_NVS_NOT_FOUND && eq2 == ESP_ERR_NVS_NOT_FOUND)) {
                ESP_LOGW(TAG, "incomplete or unreadable quiet hours, using default (off)");
            }

            char tz_buf[SETTINGS_TZ_MAX_LEN];
            size_t tz_len = sizeof(tz_buf);
            esp_err_t etz = nvs_get_str(h, KEY_TZ, tz_buf, &tz_len);
            if (etz == ESP_OK && tz_len > 1u && tz_buf[0] != '\0') {
                memcpy(tz, tz_buf, tz_len);
                tz[SETTINGS_TZ_MAX_LEN - 1u] = '\0';
            } else if (etz != ESP_ERR_NVS_NOT_FOUND) {
                ESP_LOGW(TAG, "nvs_get_str(%s) failed (%s), using default (%s)",
                         KEY_TZ, esp_err_to_name(etz), SETTINGS_TZ_DEFAULT);
            }

            int64_t bs_raw = 0;
            esp_err_t ebs = nvs_get_i64(h, KEY_BREW_START, &bs_raw);
            if (ebs == ESP_OK && bs_raw > 0) {
                brew_start = bs_raw;
            } else if (ebs != ESP_ERR_NVS_NOT_FOUND) {
                ESP_LOGW(TAG, "invalid or unreadable %s (%s), ignoring",
                         KEY_BREW_START, esp_err_to_name(ebs));
            }
        }
        nvs_close(h);
    }

    lock();
    s_thresholds = thr;
    s_sound_enabled = snd;
    s_quiet = quiet;
    memcpy(s_tz, tz, sizeof(s_tz));
    s_brew_start = brew_start;
    unlock();

    ESP_LOGI(TAG,
             "loaded thresholds %" PRIu32 "/%" PRIu32 "/%" PRIu32 "/%" PRIu32
             " s, sound %s, quiet %s, tz '%s', brew_start %" PRId64,
             thr.t_fresh_s, thr.t_perfect_s, thr.t_over_s, thr.t_spoiled_s,
             snd ? "on" : "off", quiet.enabled ? "on" : "off", tz, brew_start);
    return ESP_OK;
}

void settings_get_thresholds(brew_thresholds_t *out)
{
    if (out == NULL) {
        return;
    }
    lock();
    *out = s_thresholds;
    unlock();
}

esp_err_t settings_set_thresholds(const brew_thresholds_t *t)
{
    if (t == NULL || !brew_thresholds_valid(t)) {
        return ESP_ERR_INVALID_ARG;
    }

    lock();
    nvs_handle_t h = 0;
    esp_err_t err = nvs_open(SETTINGS_NS, NVS_READWRITE, &h);
    if (err != ESP_OK) {
        unlock();
        ESP_LOGE(TAG, "nvs_open RW failed: %s", esp_err_to_name(err));
        return err;
    }

    err = nvs_set_u8(h, KEY_CFG_VER, (uint8_t)SETTINGS_CFG_VER);
    if (err == ESP_OK) {
        err = nvs_set_u32(h, KEY_T_FRESH, t->t_fresh_s);
    }
    if (err == ESP_OK) {
        err = nvs_set_u32(h, KEY_T_PERFECT, t->t_perfect_s);
    }
    if (err == ESP_OK) {
        err = nvs_set_u32(h, KEY_T_OVER, t->t_over_s);
    }
    if (err == ESP_OK) {
        err = nvs_set_u32(h, KEY_T_SPOILED, t->t_spoiled_s);
    }
    if (err == ESP_OK) {
        err = nvs_commit(h);
    }
    nvs_close(h);

    if (err != ESP_OK) {
        unlock();
        ESP_LOGE(TAG, "NVS write thresholds failed: %s", esp_err_to_name(err));
        return err;
    }

    s_thresholds = *t;
    unlock();

    ESP_LOGI(TAG, "NVS write thresholds: %" PRIu32 "/%" PRIu32 "/%" PRIu32 "/%" PRIu32 " s",
             t->t_fresh_s, t->t_perfect_s, t->t_over_s, t->t_spoiled_s);

    esp_err_t perr = esp_event_post(SETTINGS_EVENT, SETTINGS_EVENT_THRESHOLDS_CHANGED,
                                    NULL, 0, portMAX_DELAY);
    if (perr != ESP_OK) {
        ESP_LOGW(TAG, "esp_event_post(THRESHOLDS_CHANGED) failed: %s", esp_err_to_name(perr));
    }
    return ESP_OK;
}

esp_err_t settings_reset_thresholds(void)
{
    const brew_thresholds_t def = BREW_THRESHOLDS_DEFAULT;
    return settings_set_thresholds(&def);
}

bool settings_get_sound(void)
{
    lock();
    bool snd = s_sound_enabled;
    unlock();
    return snd;
}

esp_err_t settings_set_sound(bool enabled)
{
    lock();
    nvs_handle_t h = 0;
    esp_err_t err = nvs_open(SETTINGS_NS, NVS_READWRITE, &h);
    if (err != ESP_OK) {
        unlock();
        ESP_LOGE(TAG, "nvs_open RW failed: %s", esp_err_to_name(err));
        return err;
    }

    err = nvs_set_u8(h, KEY_CFG_VER, (uint8_t)SETTINGS_CFG_VER);
    if (err == ESP_OK) {
        err = nvs_set_u8(h, KEY_SND_EN, enabled ? 1u : 0u);
    }
    if (err == ESP_OK) {
        err = nvs_commit(h);
    }
    nvs_close(h);

    if (err != ESP_OK) {
        unlock();
        ESP_LOGE(TAG, "NVS write sound failed: %s", esp_err_to_name(err));
        return err;
    }

    s_sound_enabled = enabled;
    unlock();

    ESP_LOGI(TAG, "NVS write sound: %s", enabled ? "on" : "off");

    esp_err_t perr = esp_event_post(SETTINGS_EVENT, SETTINGS_EVENT_SOUND_CHANGED,
                                    NULL, 0, portMAX_DELAY);
    if (perr != ESP_OK) {
        ESP_LOGW(TAG, "esp_event_post(SOUND_CHANGED) failed: %s", esp_err_to_name(perr));
    }
    return ESP_OK;
}

void settings_get_quiet_hours(settings_quiet_hours_t *out)
{
    if (out == NULL) {
        return;
    }
    lock();
    *out = s_quiet;
    unlock();
}

esp_err_t settings_set_quiet_hours(const settings_quiet_hours_t *q)
{
    if (q == NULL) {
        return ESP_ERR_INVALID_ARG;
    }
    if (q->enabled && (q->from_min >= MINUTES_PER_DAY || q->to_min >= MINUTES_PER_DAY ||
                       q->from_min == q->to_min)) {
        return ESP_ERR_INVALID_ARG;
    }

    lock();
    nvs_handle_t h = 0;
    esp_err_t err = nvs_open(SETTINGS_NS, NVS_READWRITE, &h);
    if (err != ESP_OK) {
        unlock();
        ESP_LOGE(TAG, "nvs_open RW failed: %s", esp_err_to_name(err));
        return err;
    }

    err = nvs_set_u8(h, KEY_CFG_VER, (uint8_t)SETTINGS_CFG_VER);
    if (err == ESP_OK) {
        if (q->enabled) {
            err = nvs_set_u16(h, KEY_QUIET_FROM, q->from_min);
            if (err == ESP_OK) {
                err = nvs_set_u16(h, KEY_QUIET_TO, q->to_min);
            }
        } else {
            esp_err_t e1 = nvs_erase_key(h, KEY_QUIET_FROM);
            if (e1 != ESP_OK && e1 != ESP_ERR_NVS_NOT_FOUND) {
                err = e1;
            }
            if (err == ESP_OK) {
                esp_err_t e2 = nvs_erase_key(h, KEY_QUIET_TO);
                if (e2 != ESP_OK && e2 != ESP_ERR_NVS_NOT_FOUND) {
                    err = e2;
                }
            }
        }
    }
    if (err == ESP_OK) {
        err = nvs_commit(h);
    }
    nvs_close(h);

    if (err != ESP_OK) {
        unlock();
        ESP_LOGE(TAG, "NVS write quiet_hours failed: %s", esp_err_to_name(err));
        return err;
    }

    if (q->enabled) {
        s_quiet = *q;
    } else {
        s_quiet.enabled = false;
        s_quiet.from_min = 0u;
        s_quiet.to_min = 0u;
    }
    unlock();

    if (q->enabled) {
        ESP_LOGI(TAG, "NVS write quiet_hours: %02u:%02u-%02u:%02u",
                 (unsigned)(q->from_min / 60u), (unsigned)(q->from_min % 60u),
                 (unsigned)(q->to_min / 60u), (unsigned)(q->to_min % 60u));
    } else {
        ESP_LOGI(TAG, "NVS write quiet_hours: off");
    }

    esp_err_t perr = esp_event_post(SETTINGS_EVENT, SETTINGS_EVENT_QUIET_CHANGED,
                                    NULL, 0, portMAX_DELAY);
    if (perr != ESP_OK) {
        ESP_LOGW(TAG, "esp_event_post(QUIET_CHANGED) failed: %s", esp_err_to_name(perr));
    }
    return ESP_OK;
}

void settings_get_tz(char *out, size_t len)
{
    if (out == NULL || len == 0u) {
        return;
    }
    lock();
    size_t slen = strlen(s_tz);
    if (slen >= len) {
        slen = len - 1u;
    }
    memcpy(out, s_tz, slen);
    out[slen] = '\0';
    unlock();
}

esp_err_t settings_set_tz(const char *tz)
{
    if (tz == NULL) {
        return ESP_ERR_INVALID_ARG;
    }
    size_t slen = strlen(tz);
    if (slen == 0u || slen >= SETTINGS_TZ_MAX_LEN) {
        return ESP_ERR_INVALID_ARG;
    }

    lock();
    nvs_handle_t h = 0;
    esp_err_t err = nvs_open(SETTINGS_NS, NVS_READWRITE, &h);
    if (err != ESP_OK) {
        unlock();
        ESP_LOGE(TAG, "nvs_open RW failed: %s", esp_err_to_name(err));
        return err;
    }

    err = nvs_set_u8(h, KEY_CFG_VER, (uint8_t)SETTINGS_CFG_VER);
    if (err == ESP_OK) {
        err = nvs_set_str(h, KEY_TZ, tz);
    }
    if (err == ESP_OK) {
        err = nvs_commit(h);
    }
    nvs_close(h);

    if (err != ESP_OK) {
        unlock();
        ESP_LOGE(TAG, "NVS write tz failed: %s", esp_err_to_name(err));
        return err;
    }

    memcpy(s_tz, tz, slen + 1u);
    unlock();

    ESP_LOGI(TAG, "NVS write tz: '%s'", tz);

    esp_err_t perr = esp_event_post(SETTINGS_EVENT, SETTINGS_EVENT_TZ_CHANGED,
                                    NULL, 0, portMAX_DELAY);
    if (perr != ESP_OK) {
        ESP_LOGW(TAG, "esp_event_post(TZ_CHANGED) failed: %s", esp_err_to_name(perr));
    }
    return ESP_OK;
}

int64_t settings_get_brew_start(void)
{
    lock();
    int64_t v = s_brew_start;
    unlock();
    return v;
}

esp_err_t settings_set_brew_start(int64_t epoch)
{
    if (epoch <= 0) {
        return ESP_ERR_INVALID_ARG;
    }

    lock();
    nvs_handle_t h = 0;
    esp_err_t err = nvs_open(SETTINGS_NS, NVS_READWRITE, &h);
    if (err != ESP_OK) {
        unlock();
        ESP_LOGE(TAG, "nvs_open RW failed: %s", esp_err_to_name(err));
        return err;
    }

    err = nvs_set_u8(h, KEY_CFG_VER, (uint8_t)SETTINGS_CFG_VER);
    if (err == ESP_OK) {
        err = nvs_set_i64(h, KEY_BREW_START, epoch);
    }
    if (err == ESP_OK) {
        err = nvs_commit(h);
    }
    nvs_close(h);

    if (err != ESP_OK) {
        unlock();
        ESP_LOGE(TAG, "NVS write brew_start failed: %s", esp_err_to_name(err));
        return err;
    }

    s_brew_start = epoch;
    unlock();

    ESP_LOGI(TAG, "NVS write brew_start: %" PRId64, epoch);
    return ESP_OK;
}

esp_err_t settings_clear_brew_start(void)
{
    lock();
    if (s_brew_start == 0) {
        unlock();
        return ESP_OK; /* 0 NVS writes when nothing is stored (AC-23, AC-29) */
    }

    nvs_handle_t h = 0;
    esp_err_t err = nvs_open(SETTINGS_NS, NVS_READWRITE, &h);
    if (err != ESP_OK) {
        unlock();
        ESP_LOGE(TAG, "nvs_open RW failed: %s", esp_err_to_name(err));
        return err;
    }

    err = nvs_erase_key(h, KEY_BREW_START);
    if (err == ESP_ERR_NVS_NOT_FOUND) {
        err = ESP_OK;
    }
    if (err == ESP_OK) {
        err = nvs_commit(h);
    }
    nvs_close(h);

    if (err != ESP_OK) {
        unlock();
        ESP_LOGE(TAG, "NVS erase brew_start failed: %s", esp_err_to_name(err));
        return err;
    }

    s_brew_start = 0;
    unlock();

    ESP_LOGI(TAG, "NVS erase brew_start");
    return ESP_OK;
}
