/*
 * Brew session on esp_timer (int64 microseconds since boot) — no tick wrap (legacy bug B1).
 * Not persisted; slice 07 adds the wall-clock epoch and resume.
 */
#include "brew_timer.h"

#include "esp_timer.h"
#include "freertos/FreeRTOS.h"

static portMUX_TYPE s_lock = portMUX_INITIALIZER_UNLOCKED;
static bool s_running;
static int64_t s_start_us;
static bool s_resumed;

void brew_timer_start(void)
{
    int64_t now = esp_timer_get_time();
    portENTER_CRITICAL(&s_lock);
    if (!s_running) {
        s_running = true;
        s_start_us = now;
    }
    portEXIT_CRITICAL(&s_lock);
}

void brew_timer_reset(void)
{
    portENTER_CRITICAL(&s_lock);
    s_running = false;
    s_start_us = 0;
    portEXIT_CRITICAL(&s_lock);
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
    int64_t elapsed = (esp_timer_get_time() - start) / 1000000;
    if (elapsed <= 0) {
        return 0;
    }
    return elapsed > (int64_t)UINT32_MAX ? UINT32_MAX : (uint32_t)elapsed;
}

bool brew_timer_take_resumed(void)
{
    portENTER_CRITICAL(&s_lock);
    bool r = s_resumed;
    s_resumed = false;
    portEXIT_CRITICAL(&s_lock);
    return r;
}
