/*
 * On-device modal interval settings overlay (FR-8, docs/design/ui-spec.md §5 & §7).
 * Contract: specs/005-settings-overlay/contracts/settings-api.md §2.
 * Geometry: specs/005-settings-overlay/data-model.md §5 (520x360 card, >=48x48 touch targets).
 *
 * Threading (constitution III): called only from the LVGL task (gear button callback).
 * Never touches NVS directly; delegates to components/settings on Kaydet / Varsayılan.
 */
#include "ui_settings_overlay.h"

#include <stdbool.h>
#include <stdint.h>

#include "esp_err.h"
#include "esp_log.h"
#include "esp_timer.h"
#include "lvgl.h"

#include "brew_model.h"
#include "settings.h"
#include "ui_alerts.h"
#include "ui_assets.h"
#include "ui_strings.h"
#include "ui_theme.h"

static const char *TAG = "ui_settings";

#define CARD_W           520
#define CARD_H           360
#define ROW_H            48
#define SPIN_BTN_W       52
#define SPIN_VAL_W       88
#define ERR_H            17
#define SW_W             56
#define SW_H             30
#define SW_EXT_CLICK     10
#define BTN_DEFAULT_W    132
#define BTN_CANCEL_W     104
#define BTN_SAVE_W       116
#define BTN_TEST_W       80
#define ACCEL_HOLD_US    2000000LL
#define FRESH_MIN_MIN    1
#define FRESH_MAX_MIN    600
#define OTHER_MAX_MIN    1440

typedef struct {
    uint8_t row;
    int8_t dir;
} spinner_arg_t;

static const spinner_arg_t s_spin_args[UI_SETTINGS_ROWS][2] = {
    { { 0, -1 }, { 0, +1 } },
    { { 1, -1 }, { 1, +1 } },
    { { 2, -1 }, { 2, +1 } },
    { { 3, -1 }, { 3, +1 } },
};

/* File-static widget handles (constitution VI) */
static lv_obj_t *s_backdrop;
static lv_obj_t *s_row_val[UI_SETTINGS_ROWS];
static lv_obj_t *s_err_label;
static lv_obj_t *s_btn_save;

/* Overlay working state (reset on every open) */
static brew_thresholds_t s_work_thr;
static brew_thresholds_t s_orig_thr;
static bool s_work_sound;
static bool s_orig_sound;
static int64_t s_press_start_us;

static uint32_t *thr_field(brew_thresholds_t *t, uint8_t row)
{
    switch (row) {
    case 0:
        return &t->t_fresh_s;
    case 1:
        return &t->t_perfect_s;
    case 2:
        return &t->t_over_s;
    default:
        return &t->t_spoiled_s;
    }
}

static void close_overlay(void)
{
    if (s_backdrop != NULL) {
        lv_obj_del(s_backdrop);
        s_backdrop = NULL;
        s_err_label = NULL;
        s_btn_save = NULL;
        for (int i = 0; i < UI_SETTINGS_ROWS; i++) {
            s_row_val[i] = NULL;
        }
    }
}

static void update_validation(void)
{
    brew_thresholds_result_t r = brew_thresholds_check(&s_work_thr);
    switch (r) {
    case BREW_THRESHOLDS_OK:
        lv_label_set_text(s_err_label, "");
        lv_obj_clear_state(s_btn_save, LV_STATE_DISABLED);
        break;
    case BREW_THRESHOLDS_NOT_INCREASING:
        lv_label_set_text(s_err_label, UI_STR_SETTINGS_ERR_ORDER);
        lv_obj_add_state(s_btn_save, LV_STATE_DISABLED);
        break;
    case BREW_THRESHOLDS_OUT_OF_RANGE:
        lv_label_set_text(s_err_label, UI_STR_SETTINGS_ERR_RANGE);
        lv_obj_add_state(s_btn_save, LV_STATE_DISABLED);
        break;
    case BREW_THRESHOLDS_NOT_WHOLE_MINUTES:
    default:
        lv_label_set_text(s_err_label, UI_STR_SETTINGS_ERR_WHOLE);
        lv_obj_add_state(s_btn_save, LV_STATE_DISABLED);
        break;
    }
}

static void step_row(uint8_t row, int32_t delta_min)
{
    uint32_t *field = thr_field(&s_work_thr, row);
    int32_t cur = (int32_t)(*field / 60u);
    int32_t max_min = (row == 0u) ? FRESH_MAX_MIN : OTHER_MAX_MIN;
    int32_t next = cur + delta_min;
    if (next < FRESH_MIN_MIN) {
        next = FRESH_MIN_MIN;
    } else if (next > max_min) {
        next = max_min;
    }
    if (next != cur) {
        *field = (uint32_t)next * 60u;
        lv_label_set_text_fmt(s_row_val[row], UI_STR_SETTINGS_MIN_FMT, (unsigned)next);
        update_validation();
    }
}

static void spinner_cb(lv_event_t *e)
{
    lv_event_code_t code = lv_event_get_code(e);
    const spinner_arg_t *arg = (const spinner_arg_t *)lv_event_get_user_data(e);
    if (code == LV_EVENT_PRESSED) {
        s_press_start_us = esp_timer_get_time();
    } else if (code == LV_EVENT_SHORT_CLICKED || code == LV_EVENT_LONG_PRESSED) {
        step_row(arg->row, (int32_t)arg->dir);
    } else if (code == LV_EVENT_LONG_PRESSED_REPEAT) {
        int64_t held_us = esp_timer_get_time() - s_press_start_us;
        int32_t step = (held_us >= ACCEL_HOLD_US) ? 5 : 1;
        step_row(arg->row, (int32_t)arg->dir * step);
    }
}

static void sound_switch_cb(lv_event_t *e)
{
    lv_obj_t *sw = lv_event_get_target(e);
    s_work_sound = lv_obj_has_state(sw, LV_STATE_CHECKED);
}

static void test_cb(lv_event_t *e)
{
    (void)e;
    ui_alerts_play_test();
}

static void default_cb(lv_event_t *e)
{
    (void)e;
    esp_err_t err = settings_reset_thresholds();
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "settings_reset_thresholds failed: %s", esp_err_to_name(err));
    }
    close_overlay();
}

static void cancel_cb(lv_event_t *e)
{
    (void)e;
    close_overlay();
}

static void save_cb(lv_event_t *e)
{
    (void)e;
    if (!brew_thresholds_valid(&s_work_thr)) {
        return;
    }

    bool thr_changed = (s_work_thr.t_fresh_s != s_orig_thr.t_fresh_s ||
                        s_work_thr.t_perfect_s != s_orig_thr.t_perfect_s ||
                        s_work_thr.t_over_s != s_orig_thr.t_over_s ||
                        s_work_thr.t_spoiled_s != s_orig_thr.t_spoiled_s);
    bool snd_changed = (s_work_sound != s_orig_sound);

    if (!thr_changed && !snd_changed) {
        ESP_LOGI(TAG, "Kaydet: no settings changed, skipping NVS write");
    }
    if (thr_changed) {
        esp_err_t err = settings_set_thresholds(&s_work_thr);
        if (err != ESP_OK) {
            ESP_LOGE(TAG, "settings_set_thresholds failed: %s", esp_err_to_name(err));
        }
    }
    if (snd_changed) {
        esp_err_t err = settings_set_sound(s_work_sound);
        if (err != ESP_OK) {
            ESP_LOGE(TAG, "settings_set_sound failed: %s", esp_err_to_name(err));
        }
    }
    close_overlay();
}

static lv_obj_t *make_row(lv_obj_t *parent)
{
    lv_obj_t *row = lv_obj_create(parent);
    lv_obj_remove_style_all(row);
    lv_obj_add_style(row, &ui_style_plain, 0);
    lv_obj_clear_flag(row, LV_OBJ_FLAG_SCROLLABLE | LV_OBJ_FLAG_CLICKABLE);
    lv_obj_set_size(row, LV_PCT(100), ROW_H);
    lv_obj_set_flex_flow(row, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(row, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    return row;
}

static lv_obj_t *make_spinner_btn(lv_obj_t *parent, const char *text, const spinner_arg_t *arg)
{
    lv_obj_t *btn = lv_btn_create(parent);
    lv_obj_remove_style_all(btn);
    lv_obj_add_style(btn, &ui_style_btn_spinner, 0);
    lv_obj_add_style(btn, &ui_style_btn_spinner_pressed, LV_STATE_PRESSED);
    lv_obj_set_size(btn, SPIN_BTN_W, ROW_H);

    lv_obj_t *l = lv_label_create(btn);
    lv_obj_set_style_text_font(l, &font_dmsans_17sb, 0);
    lv_label_set_text(l, text);
    lv_obj_center(l);

    lv_obj_add_event_cb(btn, spinner_cb, LV_EVENT_PRESSED, (void *)arg);
    lv_obj_add_event_cb(btn, spinner_cb, LV_EVENT_SHORT_CLICKED, (void *)arg);
    lv_obj_add_event_cb(btn, spinner_cb, LV_EVENT_LONG_PRESSED, (void *)arg);
    lv_obj_add_event_cb(btn, spinner_cb, LV_EVENT_LONG_PRESSED_REPEAT, (void *)arg);
    return btn;
}

static lv_obj_t *make_action_btn(lv_obj_t *parent, lv_coord_t w, const char *text,
                                 lv_style_t *style, lv_event_cb_t cb)
{
    lv_obj_t *btn = lv_btn_create(parent);
    lv_obj_remove_style_all(btn);
    lv_obj_add_style(btn, style, 0);
    lv_obj_set_size(btn, w, ROW_H);
    lv_obj_add_event_cb(btn, cb, LV_EVENT_CLICKED, NULL);

    lv_obj_t *l = lv_label_create(btn);
    lv_obj_set_style_text_font(l, &font_dmsans_17sb, 0);
    lv_label_set_text(l, text);
    lv_obj_center(l);
    return btn;
}

void ui_settings_overlay_open(void)
{
    if (s_backdrop != NULL) {
        return; /* single-instance guard (FR-015) */
    }

    settings_get_thresholds(&s_work_thr);
    s_orig_thr = s_work_thr;
    s_work_sound = settings_get_sound();
    s_orig_sound = s_work_sound;

    /* Full-screen dimmed backdrop on lv_layer_top() blocking background touches (FR-001) */
    s_backdrop = lv_obj_create(lv_layer_top());
    lv_obj_remove_style_all(s_backdrop);
    lv_obj_add_style(s_backdrop, &ui_style_modal_backdrop, 0);
    lv_obj_set_size(s_backdrop, LV_PCT(100), LV_PCT(100));
    lv_obj_set_pos(s_backdrop, 0, 0);
    lv_obj_add_flag(s_backdrop, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_clear_flag(s_backdrop, LV_OBJ_FLAG_SCROLLABLE);

    /* Centred 520x360 Design B modal card */
    lv_obj_t *card = lv_obj_create(s_backdrop);
    lv_obj_remove_style_all(card);
    lv_obj_add_style(card, &ui_style_modal_card, 0);
    lv_obj_set_size(card, CARD_W, CARD_H);
    lv_obj_center(card);
    lv_obj_clear_flag(card, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_flex_flow(card, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_flex_align(card, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START);

    /* Title (21 px) */
    lv_obj_t *title = lv_label_create(card);
    lv_obj_set_style_text_font(title, &font_dmsans_17sb, 0);
    lv_obj_set_style_text_color(title, lv_color_hex(UI_COLOR_TEXT_PRIMARY), 0);
    lv_label_set_text(title, UI_STR_SETTINGS_TITLE);

    /* Four threshold rows (4 x 48 px) */
    for (int i = 0; i < UI_SETTINGS_ROWS; i++) {
        lv_obj_t *row = make_row(card);
        lv_obj_set_style_pad_column(row, 8, 0);

        lv_obj_t *name = lv_label_create(row);
        lv_obj_set_style_text_font(name, &font_dmsans_15, 0);
        lv_obj_set_style_text_color(name, lv_color_hex(UI_COLOR_TEXT_PRIMARY), 0);
        lv_label_set_text(name, ui_str_settings_row[i]);
        lv_obj_set_flex_grow(name, 1);

        make_spinner_btn(row, UI_STR_SETTINGS_MINUS, &s_spin_args[i][0]);

        lv_obj_t *val = lv_label_create(row);
        lv_obj_set_style_text_font(val, &font_dmmono_14, 0);
        lv_obj_set_style_text_color(val, lv_color_hex(UI_COLOR_TEXT_PRIMARY), 0);
        lv_obj_set_width(val, SPIN_VAL_W);
        lv_obj_set_style_text_align(val, LV_TEXT_ALIGN_CENTER, 0);
        lv_label_set_text_fmt(val, UI_STR_SETTINGS_MIN_FMT, (unsigned)(*thr_field(&s_work_thr, (uint8_t)i) / 60u));
        s_row_val[i] = val;

        make_spinner_btn(row, UI_STR_SETTINGS_PLUS, &s_spin_args[i][1]);
    }

    /* Validation error line (17 px reserved height, FR-005 / AC-10) */
    s_err_label = lv_label_create(card);
    lv_obj_set_style_text_font(s_err_label, &font_dmsans_14, 0);
    lv_obj_set_style_text_color(s_err_label, lv_color_hex(UI_COLOR_DANGER), 0);
    lv_obj_set_size(s_err_label, LV_PCT(100), ERR_H);
    lv_label_set_long_mode(s_err_label, LV_LABEL_LONG_CLIP);
    lv_label_set_text(s_err_label, "");

    /* Sound preference row (48 px): "Sesli uyarı" + switch + Test button (FR-009, FR-31) */
    lv_obj_t *sound_row = make_row(card);
    lv_obj_set_style_pad_column(sound_row, 18, 0);
    lv_obj_t *sound_lbl = lv_label_create(sound_row);
    lv_obj_set_style_text_font(sound_lbl, &font_dmsans_15, 0);
    lv_obj_set_style_text_color(sound_lbl, lv_color_hex(UI_COLOR_TEXT_PRIMARY), 0);
    lv_label_set_text(sound_lbl, UI_STR_SETTINGS_SOUND);
    lv_obj_set_flex_grow(sound_lbl, 1);

    lv_obj_t *sw = lv_switch_create(sound_row);
    lv_obj_remove_style_all(sw);
    lv_obj_add_style(sw, &ui_style_switch_main, LV_PART_MAIN);
    lv_obj_add_style(sw, &ui_style_switch_ind, LV_PART_INDICATOR | LV_STATE_CHECKED);
    lv_obj_add_style(sw, &ui_style_switch_knob, LV_PART_KNOB);
    lv_obj_set_size(sw, SW_W, SW_H);
    lv_obj_set_ext_click_area(sw, SW_EXT_CLICK); /* 76x50 touch target >= 48x48 */
    if (s_work_sound) {
        lv_obj_add_state(sw, LV_STATE_CHECKED);
    }
    lv_obj_add_event_cb(sw, sound_switch_cb, LV_EVENT_VALUE_CHANGED, NULL);

    make_action_btn(sound_row, BTN_TEST_W, UI_STR_SETTINGS_BTN_TEST, &ui_style_btn_outline, test_cb);

    /* Action buttons row (48 px): [Varsayılan] <spacer> [İptal] [Kaydet] */
    lv_obj_t *action_row = make_row(card);
    lv_obj_set_style_pad_column(action_row, 10, 0);

    make_action_btn(action_row, BTN_DEFAULT_W, UI_STR_SETTINGS_BTN_DEFAULT, &ui_style_btn_outline, default_cb);

    lv_obj_t *spacer = lv_obj_create(action_row);
    lv_obj_remove_style_all(spacer);
    lv_obj_add_style(spacer, &ui_style_plain, 0);
    lv_obj_clear_flag(spacer, LV_OBJ_FLAG_SCROLLABLE | LV_OBJ_FLAG_CLICKABLE);
    lv_obj_set_height(spacer, 1);
    lv_obj_set_flex_grow(spacer, 1);

    make_action_btn(action_row, BTN_CANCEL_W, UI_STR_SETTINGS_BTN_CANCEL, &ui_style_btn_outline, cancel_cb);

    s_btn_save = make_action_btn(action_row, BTN_SAVE_W, UI_STR_SETTINGS_BTN_SAVE, &ui_style_btn_primary, save_cb);
    lv_obj_set_style_bg_color(s_btn_save, lv_color_hex(UI_COLOR_OK), 0);
    lv_obj_set_style_text_color(s_btn_save, lv_color_hex(UI_COLOR_BG), 0);
    lv_obj_add_style(s_btn_save, &ui_style_btn_disabled, LV_STATE_DISABLED);

    update_validation();
}
