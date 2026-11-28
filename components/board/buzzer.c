/*
 * Non-blocking external buzzer driver — LEDC PWM (passive) or GPIO (active) + esp_timer chain.
 * Contract: specs/006-sound-alerts/contracts/alerts-api.md §2.
 * Threading (constitution III): zero LVGL calls; state guarded by static FreeRTOS mutex.
 */
#include "buzzer.h"

#include <stdbool.h>
#include <string.h>

#include "driver/gpio.h"
#include "driver/ledc.h"
#include "esp_log.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"
#include "sdkconfig.h"

static const char *TAG = "buzzer";

#if defined(CONFIG_TEA_BUZZER_ACTIVE_LOW)
#define BUZZER_IDLE_LEVEL   1u
#define BUZZER_ACTIVE_LEVEL 0u
#else
#define BUZZER_IDLE_LEVEL   0u
#define BUZZER_ACTIVE_LEVEL 1u
#endif

#define BUZZER_DEFAULT_FREQ_HZ 2700u
#define BUZZER_DUTY_50_PCT     128u /* 8-bit LEDC resolution */

static StaticSemaphore_t s_mutex_buf;
static SemaphoreHandle_t s_mutex;
static esp_timer_handle_t s_timer;
static bool s_ready;

static buzzer_note_t s_notes[BUZZER_MAX_NOTES];
static size_t s_note_count;
static uint8_t s_repeat_left;
static size_t s_idx;
static bool s_in_on_phase;
static bool s_active;
static uint32_t s_last_freq;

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

static void hw_set(bool on, uint32_t freq_hz)
{
#if CONFIG_TEA_BUZZER_GPIO < 0
    (void)on;
    (void)freq_hz;
#elif defined(CONFIG_TEA_BUZZER_ACTIVE)
    (void)freq_hz;
    gpio_set_level((gpio_num_t)CONFIG_TEA_BUZZER_GPIO,
                   on ? (uint32_t)BUZZER_ACTIVE_LEVEL : (uint32_t)BUZZER_IDLE_LEVEL);
#else
    if (!on || freq_hz == 0u) {
        ledc_stop(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_0, BUZZER_IDLE_LEVEL);
        return;
    }
    if (freq_hz != s_last_freq) {
        if (ledc_set_freq(LEDC_LOW_SPEED_MODE, LEDC_TIMER_0, freq_hz) == ESP_OK) {
            s_last_freq = freq_hz;
        }
    }
    ledc_set_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_0, BUZZER_DUTY_50_PCT);
    ledc_update_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_0);
#endif
}

static void start_note_locked(void)
{
    while (s_active) {
        const buzzer_note_t *n = &s_notes[s_idx];
        if (n->on_ms > 0u) {
            s_in_on_phase = true;
            hw_set(true, n->freq_hz);
            esp_timer_start_once(s_timer, (uint64_t)n->on_ms * 1000ULL);
            return;
        }
        if (n->off_ms > 0u) {
            s_in_on_phase = false;
            hw_set(false, 0u);
            esp_timer_start_once(s_timer, (uint64_t)n->off_ms * 1000ULL);
            return;
        }
        /* Skip zero-duration note cleanly. */
        s_idx++;
        if (s_idx >= s_note_count) {
            if (s_repeat_left <= 1u) {
                s_active = false;
                hw_set(false, 0u);
                return;
            }
            s_repeat_left--;
            s_idx = 0u;
        }
    }
}

static void timer_cb(void *arg)
{
    (void)arg;
    lock();
    /* Guard against stale wakeup if buzzer_play() already re-armed the timer (contract B3/B5). */
    if (!s_active || esp_timer_is_active(s_timer)) {
        unlock();
        return;
    }

    if (s_in_on_phase) {
        hw_set(false, 0u);
        uint16_t off_ms = s_notes[s_idx].off_ms;
        if (off_ms > 0u) {
            s_in_on_phase = false;
            esp_timer_start_once(s_timer, (uint64_t)off_ms * 1000ULL);
            unlock();
            return;
        }
    }

    s_idx++;
    if (s_idx >= s_note_count) {
        if (s_repeat_left <= 1u) {
            s_active = false;
            hw_set(false, 0u);
            unlock();
            return;
        }
        s_repeat_left--;
        s_idx = 0u;
    }

    start_note_locked();
    unlock();
}

esp_err_t buzzer_init(void)
{
    if (s_ready) {
        return ESP_OK;
    }
    if (s_mutex == NULL) {
        s_mutex = xSemaphoreCreateMutexStatic(&s_mutex_buf);
    }

#if CONFIG_TEA_BUZZER_GPIO < 0
    ESP_LOGI(TAG, "buzzer disabled (CONFIG_TEA_BUZZER_GPIO < 0)");
    s_ready = true;
    return ESP_OK;
#else
#if defined(CONFIG_TEA_BUZZER_ACTIVE)
    gpio_config_t io = {
        .pin_bit_mask = 1ULL << CONFIG_TEA_BUZZER_GPIO,
        .mode = GPIO_MODE_OUTPUT,
        .pull_up_en = GPIO_PULLUP_DISABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_DISABLE,
    };
    esp_err_t err = gpio_config(&io);
    if (err != ESP_OK) {
        return err;
    }
    gpio_set_level((gpio_num_t)CONFIG_TEA_BUZZER_GPIO, (uint32_t)BUZZER_IDLE_LEVEL);
    ESP_LOGI(TAG, "init active buzzer on GPIO%d (%s)", CONFIG_TEA_BUZZER_GPIO,
             BUZZER_IDLE_LEVEL ? "active-low" : "active-high");
#else
    ledc_timer_config_t tcfg = {
        .speed_mode = LEDC_LOW_SPEED_MODE,
        .duty_resolution = LEDC_TIMER_8_BIT,
        .timer_num = LEDC_TIMER_0,
        .freq_hz = BUZZER_DEFAULT_FREQ_HZ,
        .clk_cfg = LEDC_AUTO_CLK,
    };
    esp_err_t err = ledc_timer_config(&tcfg);
    if (err != ESP_OK) {
        return err;
    }
    s_last_freq = BUZZER_DEFAULT_FREQ_HZ;

    ledc_channel_config_t ccfg = {
        .gpio_num = CONFIG_TEA_BUZZER_GPIO,
        .speed_mode = LEDC_LOW_SPEED_MODE,
        .channel = LEDC_CHANNEL_0,
        .intr_type = LEDC_INTR_DISABLE,
        .timer_sel = LEDC_TIMER_0,
        .duty = 0u,
        .hpoint = 0,
        .flags.output_invert = BUZZER_IDLE_LEVEL,
    };
    err = ledc_channel_config(&ccfg);
    if (err != ESP_OK) {
        return err;
    }
    ledc_stop(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_0, BUZZER_IDLE_LEVEL);
    ESP_LOGI(TAG, "init passive buzzer on GPIO%d (LEDC ch0, %s)", CONFIG_TEA_BUZZER_GPIO,
             BUZZER_IDLE_LEVEL ? "active-low" : "active-high");
#endif

    const esp_timer_create_args_t targs = {
        .callback = timer_cb,
        .arg = NULL,
        .dispatch_method = ESP_TIMER_TASK,
        .name = "buzzer",
        .skip_unhandled_events = false,
    };
    err = esp_timer_create(&targs, &s_timer);
    if (err != ESP_OK) {
        return err;
    }

    s_ready = true;
    return ESP_OK;
#endif
}

void buzzer_play(const buzzer_note_t *pattern, size_t n, uint8_t repeat)
{
    if (!s_ready || s_timer == NULL || pattern == NULL || n == 0u || repeat == 0u) {
        return;
    }
    if (n > BUZZER_MAX_NOTES) {
        n = BUZZER_MAX_NOTES;
    }

    lock();
    (void)esp_timer_stop(s_timer);
    hw_set(false, 0u);

    memcpy(s_notes, pattern, n * sizeof(buzzer_note_t));
    s_note_count = n;
    s_repeat_left = repeat;
    s_idx = 0u;
    s_in_on_phase = false;
    s_active = true;

    start_note_locked();
    unlock();
}

void buzzer_stop(void)
{
    if (!s_ready || s_timer == NULL) {
        return;
    }
    lock();
    s_active = false;
    (void)esp_timer_stop(s_timer);
    hw_set(false, 0u);
    unlock();
}
