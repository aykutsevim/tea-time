/*
 * Sound and visual alert controller (FR-29..FR-34, docs/design/ui-spec.md §5a).
 * Contract: specs/006-sound-alerts/contracts/alerts-api.md §5.
 * Threading (constitution III): every function runs strictly on the LVGL task.
 */
#include "ui_alerts.h"

#include <time.h>

#include "esp_log.h"
#include "lvgl.h"

#include "brew_model.h"
#include "brew_timer.h"
#include "buzzer.h"
#include "settings.h"
#include "ui_assets.h"
#include "ui_strings.h"
#include "ui_theme.h"

static const char *TAG = "ui_alerts";

#define CLOCK_VALID_EPOCH 1700000000LL
#define TOAST_HEIGHT      120
#define TOAST_TIMEOUT_MS  60000u
#define BUZZER_FREQ_HZ    2700u

/* Patterns (functional-spec §7a, data-model.md §1) */
static const buzzer_note_t PAT_FRESH_REPEAT[] = {
    { BUZZER_FREQ_HZ, 150u, 150u },
    { BUZZER_FREQ_HZ, 150u, 150u },
    { BUZZER_FREQ_HZ, 150u, 9250u }, /* 10.0 s total cycle x 6 repeats = 60 s max */
};

static const buzzer_note_t PAT_PERFECT[] = {
    { BUZZER_FREQ_HZ, 150u, 150u },
    { BUZZER_FREQ_HZ, 150u, 0u },
};

static const buzzer_note_t PAT_SPOILED[] = {
    { BUZZER_FREQ_HZ, 800u, 0u },
};

static const buzzer_note_t PAT_TEST[] = {
    { BUZZER_FREQ_HZ, 150u, 150u },
    { BUZZER_FREQ_HZ, 150u, 150u },
    { BUZZER_FREQ_HZ, 150u, 0u },
};

/* File-static state & widget handles (constitution VI) */
static bool s_initialized;
static brew_state_t s_prev_state = BREW_IDLE;
static lv_obj_t *s_toast_catcher;
static lv_timer_t *s_toast_timer;

static void dismiss_toast(void)
{
    if (s_toast_timer != NULL) {
        lv_timer_del(s_toast_timer);
        s_toast_timer = NULL;
    }
    if (s_toast_catcher != NULL) {
        lv_obj_del(s_toast_catcher);
        s_toast_catcher = NULL;
    }
}

static void toast_timeout_cb(lv_timer_t *t)
{
    (void)t;
    s_toast_timer = NULL; /* repeat_count=1 deletes timer after callback returns */
    buzzer_stop();
    if (s_toast_catcher != NULL) {
        lv_obj_del(s_toast_catcher);
        s_toast_catcher = NULL;
    }
}

static void toast_touch_cb(lv_event_t *e)
{
    lv_event_code_t code = lv_event_get_code(e);
    if (code == LV_EVENT_PRESSED) {
        /* Instant silence on touch-down; keep catcher alive until release so zero pass-through. */
        buzzer_stop();
    } else if (code == LV_EVENT_RELEASED || code == LV_EVENT_PRESS_LOST) {
        buzzer_stop();
        dismiss_toast();
    }
}

static void show_ready_toast(void)
{
    dismiss_toast();

    s_toast_catcher = lv_obj_create(lv_layer_top());
    lv_obj_remove_style_all(s_toast_catcher);
    lv_obj_add_style(s_toast_catcher, &ui_style_toast_catcher, 0);
    lv_obj_set_size(s_toast_catcher, LV_PCT(100), LV_PCT(100));
    lv_obj_set_pos(s_toast_catcher, 0, 0);
    lv_obj_add_flag(s_toast_catcher, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_clear_flag(s_toast_catcher, LV_OBJ_FLAG_SCROLLABLE | LV_OBJ_FLAG_EVENT_BUBBLE);

    lv_obj_add_event_cb(s_toast_catcher, toast_touch_cb, LV_EVENT_PRESSED, NULL);
    lv_obj_add_event_cb(s_toast_catcher, toast_touch_cb, LV_EVENT_RELEASED, NULL);
    lv_obj_add_event_cb(s_toast_catcher, toast_touch_cb, LV_EVENT_PRESS_LOST, NULL);

    lv_obj_t *banner = lv_obj_create(s_toast_catcher);
    lv_obj_remove_style_all(banner);
    lv_obj_add_style(banner, &ui_style_toast_banner, 0);
    lv_obj_set_size(banner, LV_PCT(100), TOAST_HEIGHT);
    lv_obj_align(banner, LV_ALIGN_CENTER, 0, 0);
    lv_obj_clear_flag(banner, LV_OBJ_FLAG_CLICKABLE | LV_OBJ_FLAG_SCROLLABLE);

    lv_obj_t *lbl = lv_label_create(banner);
    lv_obj_set_style_text_font(lbl, &font_dmsans_31b, 0);
    lv_obj_set_style_text_color(lbl, lv_color_hex(UI_COLOR_BG), 0);
    lv_label_set_text(lbl, UI_STR_TOAST_READY);
    lv_obj_center(lbl);

    s_toast_timer = lv_timer_create(toast_timeout_cb, TOAST_TIMEOUT_MS, NULL);
    lv_timer_set_repeat_count(s_toast_timer, 1);
}

static bool sound_allowed(void)
{
    if (!settings_get_sound()) {
        return false;
    }

    time_t now = time(NULL);
    if ((int64_t)now > CLOCK_VALID_EPOCH) {
        settings_quiet_hours_t q;
        settings_get_quiet_hours(&q);
        if (q.enabled) {
            struct tm lt;
            localtime_r(&now, &lt);
            uint16_t now_min = (uint16_t)(lt.tm_hour * 60 + lt.tm_min);
            if (brew_quiet_hours_active(true, q.from_min, q.to_min, now_min)) {
                return false;
            }
        }
    }
    return true;
}

void ui_alerts_stop(void)
{
    buzzer_stop();
    dismiss_toast();
}

void ui_alerts_on_sound_changed(bool enabled)
{
    if (!enabled) {
        buzzer_stop();
    }
}

void ui_alerts_play_test(void)
{
    ESP_LOGI(TAG, "buzzer test");
    buzzer_play(PAT_TEST, sizeof(PAT_TEST) / sizeof(PAT_TEST[0]), 1u);
}

void ui_alerts_on_state(brew_state_t state)
{
    if (!s_initialized) {
        s_prev_state = state;
        s_initialized = true;
        return; /* suppress on boot / first evaluation (FR-32) */
    }
    if (brew_timer_take_resumed()) {
        s_prev_state = state;
        return; /* suppress on brew resume after reboot (FR-32) */
    }
    if (state == s_prev_state) {
        return;
    }

    brew_state_t prev = s_prev_state;
    s_prev_state = state;

    if (prev == BREW_FRESH && state != BREW_FRESH) {
        buzzer_stop();
        dismiss_toast();
    }
    if (state == BREW_IDLE) {
        ui_alerts_stop();
        return;
    }

    brew_state_t alert = brew_alert_state(prev, state);
    switch (alert) {
    case BREW_FRESH:
        ESP_LOGI(TAG, "alert: FRESH (sound=%s)", sound_allowed() ? "on" : "muted");
        show_ready_toast();
        if (sound_allowed()) {
            buzzer_play(PAT_FRESH_REPEAT, sizeof(PAT_FRESH_REPEAT) / sizeof(PAT_FRESH_REPEAT[0]), 6u);
        }
        break;
    case BREW_PERFECT:
        ESP_LOGI(TAG, "alert: PERFECT (sound=%s)", sound_allowed() ? "on" : "muted");
        if (sound_allowed()) {
            buzzer_play(PAT_PERFECT, sizeof(PAT_PERFECT) / sizeof(PAT_PERFECT[0]), 1u);
        }
        break;
    case BREW_SPOILED:
        ESP_LOGI(TAG, "alert: SPOILED (sound=%s)", sound_allowed() ? "on" : "muted");
        if (sound_allowed()) {
            buzzer_play(PAT_SPOILED, sizeof(PAT_SPOILED) / sizeof(PAT_SPOILED[0]), 1u);
        }
        break;
    default:
        break;
    }
}
