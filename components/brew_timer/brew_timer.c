/*
 * Brew session on esp_timer (int64 microseconds since boot) with wall-clock NVS resume (FR-14, FR-32).
 * Contract: specs/008-time-sync/contracts/time-resume-api.md §4
 * Design:   specs/008-time-sync/research.md R4, data-model.md §3
 */
#include "brew_timer.h"

#include <inttypes.h>
#include <time.h>

#include "esp_event.h"
#include "esp_log.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"

#include "brew_model.h"
#include "settings.h"
#include "time_sync.h"

static const char *TAG = "brew_timer";

static portMUX_TYPE s_lock = portMUX_INITIALIZER_UNLOCKED;
static bool s_running;
static int64_t s_start_us;
static int64_t s_start_epoch;         /* > 0 when started synced or resumed from NVS */
static int64_t s_display_start_epoch; /* derived once for late mid-brew sync (0 NVS writes) */
static bool s_resumed;
static bool s_initialized;
static bool s_boot_resume_done;

static void try_resume_from_nvs(void)
{
    if (s_boot_resume_done || !time_sync_is_valid()) {
        return; /* one-shot guard: hourly SNTP resyncs are a strict 0-write no-op */
    }
    s_boot_resume_done = true;

    int64_t saved = settings_get_brew_start();
    if (saved <= 0) {
        return;
    }

    portENTER_CRITICAL(&s_lock);
    bool running = s_running;
    int64_t start_epoch = s_start_epoch;
    portEXIT_CRITICAL(&s_lock);

    if (running) {
        if (start_epoch == 0) {
            /* User manually started an unsynced brew before first sync; discard stale pre-reboot start. */
            ESP_LOGI(TAG, "manual brew already running before sync; clearing stale brew_start=%" PRId64,
                     saved);
            (void)settings_clear_brew_start();
        }
        return;
    }

    int64_t now_epoch = (int64_t)time(NULL);
    uint32_t elapsed_s = 0u;
    if (!brew_resume_elapsed_s(saved, now_epoch, &elapsed_s)) {
        ESP_LOGW(TAG, "discarding stale/future brew_start=%" PRId64 " (now=%" PRId64 ")",
                 saved, now_epoch);
        (void)settings_clear_brew_start();
        return;
    }

    int64_t start_us = esp_timer_get_time() - (int64_t)elapsed_s * 1000000LL;
    bool applied = false;
    portENTER_CRITICAL(&s_lock);
    if (!s_running) {
        s_running = true;
        s_start_us = start_us;
        s_start_epoch = saved;
        s_display_start_epoch = saved;
        s_resumed = true;
        applied = true;
    }
    portEXIT_CRITICAL(&s_lock);

    if (applied) {
        ESP_LOGI(TAG, "resumed brew from NVS: start_epoch=%" PRId64 ", elapsed=%" PRIu32 " s",
                 saved, elapsed_s);
    }
}

static void on_time_synced(void *arg, esp_event_base_t base, int32_t id, void *data)
{
    (void)arg;
    (void)base;
    (void)id;
    (void)data;
    try_resume_from_nvs();
}

void brew_timer_init(void)
{
    if (s_initialized) {
        return;
    }
    s_initialized = true;
    ESP_ERROR_CHECK(esp_event_handler_register(TIME_EVENT, TIME_EVENT_SYNCED, on_time_synced, NULL));
    try_resume_from_nvs();
}

void brew_timer_start(void)
{
    int64_t now_us = esp_timer_get_time();
    int64_t now_epoch = time_sync_is_valid() ? (int64_t)time(NULL) : 0;
    bool started = false;

    portENTER_CRITICAL(&s_lock);
    if (!s_running) {
        s_running = true;
        s_start_us = now_us;
        s_start_epoch = now_epoch;
        s_display_start_epoch = now_epoch;
        s_resumed = false;
        started = true;
    }
    portEXIT_CRITICAL(&s_lock);

    if (started && now_epoch > 0) {
        (void)settings_set_brew_start(now_epoch);
    }
}

void brew_timer_reset(void)
{
    portENTER_CRITICAL(&s_lock);
    s_running = false;
    s_start_us = 0;
    s_start_epoch = 0;
    s_display_start_epoch = 0;
    s_resumed = false;
    portEXIT_CRITICAL(&s_lock);

    (void)settings_clear_brew_start();
}

bool brew_timer_running(void)
{
    portENTER_CRITICAL(&s_lock);
    bool running = s_running;
    portEXIT_CRITICAL(&s_lock);
    return running;
}

uint32_t brew_timer_elapsed_s(void)
{
    portENTER_CRITICAL(&s_lock);
    bool running = s_running;
    int64_t start = s_start_us;
    portEXIT_CRITICAL(&s_lock);
    if (!running) {
        return 0;
    }
    int64_t elapsed = (esp_timer_get_time() - start) / 1000000LL;
    if (elapsed <= 0) {
        return 0;
    }
    return elapsed > (int64_t)UINT32_MAX ? UINT32_MAX : (uint32_t)elapsed;
}

int64_t brew_timer_start_epoch(void)
{
    portENTER_CRITICAL(&s_lock);
    bool running = s_running;
    int64_t ep = s_display_start_epoch;
    int64_t start_us = s_start_us;
    portEXIT_CRITICAL(&s_lock);

    if (!running) {
        return 0;
    }
    if (ep > 0) {
        return ep;
    }
    if (!time_sync_is_valid()) {
        return 0;
    }

    int64_t elapsed_s = (esp_timer_get_time() - start_us) / 1000000LL;
    if (elapsed_s < 0) {
        elapsed_s = 0;
    }
    int64_t derived = (int64_t)time(NULL) - elapsed_s;
    if (derived <= 0) {
        return 0;
    }

    portENTER_CRITICAL(&s_lock);
    if (s_running && s_display_start_epoch == 0) {
        s_display_start_epoch = derived;
    }
    ep = s_display_start_epoch;
    portEXIT_CRITICAL(&s_lock);
    return ep;
}

bool brew_timer_take_resumed(void)
{
    portENTER_CRITICAL(&s_lock);
    bool r = s_resumed;
    s_resumed = false;
    portEXIT_CRITICAL(&s_lock);
    return r;
}
