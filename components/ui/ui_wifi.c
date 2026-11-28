/*
 * Main-screen Wi-Fi header icon, provisioning banner, tap toast, and forget confirmation dialog.
 * Contract: specs/007-wifi-provisioning/contracts/net-web-api.md §5–§6
 * Geometry: specs/007-wifi-provisioning/data-model.md §4
 * Threading (constitution III): every function runs strictly on the LVGL task.
 */
#include "ui_wifi.h"

#include <stdio.h>
#include <string.h>

#include "esp_log.h"
#include "lvgl.h"
#include "sdkconfig.h"

#include "ui_assets.h"
#include "ui_strings.h"
#include "ui_theme.h"

static const char *TAG = "ui_wifi";

#define HOLD_FORGET_MS     3000u
#define TOAST_DURATION_MS  3000u
#define BLINK_HALF_MS      500u

#define BANNER_CARD_W      560
#define BANNER_CARD_H      256
#define QR_SIZE            136
#define QR_BOX_SIZE        152
#define FORGET_CARD_W      440
#define FORGET_CARD_H      204
#define ACTION_BTN_H       48
#define ACTION_BTN_W       118

/* File-static widget handles and state (constitution VI) */
static lv_obj_t *s_wifi_btn;
static lv_obj_t *s_icon_lbl;
static lv_obj_t *s_ap_badge;
static lv_obj_t *s_banner_backdrop;
static lv_obj_t *s_toast_box;
static lv_timer_t *s_toast_timer;
static lv_obj_t *s_forget_backdrop;
static lv_timer_t *s_hold_timer;

static wifi_mgr_status_t s_last_status;
static bool s_has_status;
static int s_shown_state = -1;
static bool s_blinking;
static bool s_banner_auto_shown;
static bool s_long_fired;

/* ---- Helpers ---------------------------------------------------------------------------------- */
static void anim_opa_cb(void *obj, int32_t v)
{
    lv_obj_set_style_text_opa((lv_obj_t *)obj, (lv_opa_t)v, 0);
}

static void set_blink(bool enable)
{
    if (enable == s_blinking || s_icon_lbl == NULL) {
        return;
    }
    s_blinking = enable;
    if (enable) {
        lv_anim_t a;
        lv_anim_init(&a);
        lv_anim_set_var(&a, s_icon_lbl);
        lv_anim_set_exec_cb(&a, anim_opa_cb);
        lv_anim_set_values(&a, LV_OPA_COVER, LV_OPA_20);
        lv_anim_set_time(&a, BLINK_HALF_MS);
        lv_anim_set_playback_time(&a, BLINK_HALF_MS);
        lv_anim_set_repeat_count(&a, LV_ANIM_REPEAT_INFINITE);
        lv_anim_start(&a);
    } else {
        lv_anim_del(s_icon_lbl, anim_opa_cb);
        lv_obj_set_style_text_opa(s_icon_lbl, LV_OPA_COVER, 0);
    }
}

static void close_toast(void)
{
    if (s_toast_timer != NULL) {
        lv_timer_del(s_toast_timer);
        s_toast_timer = NULL;
    }
    if (s_toast_box != NULL) {
        lv_obj_del(s_toast_box);
        s_toast_box = NULL;
    }
}

static void close_banner(void)
{
    if (s_banner_backdrop != NULL) {
        lv_obj_del(s_banner_backdrop);
        s_banner_backdrop = NULL;
    }
}

static void close_forget_dialog(void)
{
    if (s_forget_backdrop != NULL) {
        lv_obj_del(s_forget_backdrop);
        s_forget_backdrop = NULL;
    }
}

static void cancel_hold_timer(void)
{
    if (s_hold_timer != NULL) {
        lv_timer_del(s_hold_timer);
        s_hold_timer = NULL;
    }
}

/* ---- Toast (3 s non-blocking pill below header) ----------------------------------------------- */
static void toast_timeout_cb(lv_timer_t *t)
{
    (void)t;
    s_toast_timer = NULL; /* repeat_count=1 auto-deletes */
    if (s_toast_box != NULL) {
        lv_obj_del(s_toast_box);
        s_toast_box = NULL;
    }
}

static void toast_click_cb(lv_event_t *e)
{
    (void)e;
    close_toast();
}

static void show_toast(const char *text)
{
    close_toast();

    s_toast_box = lv_obj_create(lv_layer_top());
    lv_obj_remove_style_all(s_toast_box);
    lv_obj_add_style(s_toast_box, &ui_style_wifi_toast, 0);
    lv_obj_set_size(s_toast_box, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
    lv_obj_set_style_max_width(s_toast_box, 420, 0);
    lv_obj_align(s_toast_box, LV_ALIGN_TOP_RIGHT, -24, 94);
    lv_obj_add_flag(s_toast_box, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_clear_flag(s_toast_box, LV_OBJ_FLAG_SCROLLABLE | LV_OBJ_FLAG_EVENT_BUBBLE);
    lv_obj_add_event_cb(s_toast_box, toast_click_cb, LV_EVENT_CLICKED, NULL);

    lv_obj_t *lbl = lv_label_create(s_toast_box);
    lv_obj_set_style_text_font(lbl, &font_dmsans_15, 0);
    lv_obj_set_style_text_color(lbl, lv_color_hex(UI_COLOR_TEXT_PRIMARY), 0);
    lv_label_set_text(lbl, text);

    s_toast_timer = lv_timer_create(toast_timeout_cb, TOAST_DURATION_MS, NULL);
    lv_timer_set_repeat_count(s_toast_timer, 1);
}

static void show_toast_connected(void)
{
    char buf[96];
    snprintf(buf, sizeof(buf), UI_STR_WIFI_TOAST_CONNECTED_FMT, s_last_status.ssid,
             s_last_status.ip);
    show_toast(buf);
}

static void show_toast_connecting(void)
{
    char buf[96];
    snprintf(buf, sizeof(buf), UI_STR_WIFI_TOAST_CONNECTING_FMT, s_last_status.ssid);
    show_toast(buf);
}

/* ---- Provisioning banner (dismissible modal card + optional QR) ------------------------------- */
static void banner_close_cb(lv_event_t *e)
{
    (void)e;
    close_banner();
}

static void banner_backdrop_cb(lv_event_t *e)
{
    if (lv_event_get_target(e) == s_banner_backdrop) {
        close_banner();
    }
}

static void open_provisioning_banner(void)
{
    if (s_banner_backdrop != NULL || s_forget_backdrop != NULL || !s_has_status) {
        return; /* single-instance guard */
    }
    close_toast();

    s_banner_backdrop = lv_obj_create(lv_layer_top());
    lv_obj_remove_style_all(s_banner_backdrop);
    lv_obj_add_style(s_banner_backdrop, &ui_style_modal_backdrop, 0);
    lv_obj_set_size(s_banner_backdrop, LV_PCT(100), LV_PCT(100));
    lv_obj_set_pos(s_banner_backdrop, 0, 0);
    lv_obj_add_flag(s_banner_backdrop, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_clear_flag(s_banner_backdrop, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_add_event_cb(s_banner_backdrop, banner_backdrop_cb, LV_EVENT_CLICKED, NULL);

    lv_obj_t *card = lv_obj_create(s_banner_backdrop);
    lv_obj_remove_style_all(card);
    lv_obj_add_style(card, &ui_style_modal_card, 0);
    lv_obj_set_size(card, BANNER_CARD_W, BANNER_CARD_H);
    lv_obj_center(card);
    lv_obj_set_style_pad_all(card, 22, 0);
    lv_obj_set_style_pad_column(card, 20, 0);
    lv_obj_clear_flag(card, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_flex_flow(card, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(card, LV_FLEX_ALIGN_SPACE_BETWEEN, LV_FLEX_ALIGN_CENTER,
                          LV_FLEX_ALIGN_CENTER);

    lv_obj_t *left = lv_obj_create(card);
    lv_obj_remove_style_all(left);
    lv_obj_add_style(left, &ui_style_plain, 0);
    lv_obj_set_size(left, LV_PCT(100), LV_PCT(100));
    lv_obj_set_flex_grow(left, 1);
    lv_obj_clear_flag(left, LV_OBJ_FLAG_SCROLLABLE | LV_OBJ_FLAG_CLICKABLE);
    lv_obj_set_flex_flow(left, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_flex_align(left, LV_FLEX_ALIGN_SPACE_BETWEEN, LV_FLEX_ALIGN_START,
                          LV_FLEX_ALIGN_START);

    lv_obj_t *title = lv_label_create(left);
    lv_obj_set_style_text_font(title, &font_dmsans_17sb, 0);
    lv_obj_set_style_text_color(title, lv_color_hex(UI_COLOR_WARN), 0);
    lv_label_set_text(title, UI_STR_WIFI_BANNER_TITLE);

    lv_obj_t *msg = lv_label_create(left);
    lv_obj_set_style_text_font(msg, &font_dmsans_15, 0);
    lv_obj_set_style_text_color(msg, lv_color_hex(UI_COLOR_TEXT_PRIMARY), 0);
    lv_obj_set_width(msg, LV_PCT(100));
    lv_label_set_long_mode(msg, LV_LABEL_LONG_WRAP);
    lv_label_set_text_fmt(msg, UI_STR_WIFI_BANNER_MSG_FMT, s_last_status.ap_ssid);

    lv_obj_t *pw = lv_label_create(left);
    lv_obj_set_style_text_font(pw, &font_dmsans_17sb, 0);
    lv_obj_set_style_text_color(pw, lv_color_hex(UI_COLOR_TEXT_PRIMARY), 0);
    lv_label_set_text_fmt(pw, UI_STR_WIFI_BANNER_PASS_FMT, s_last_status.ap_password);

    lv_obj_t *btn_close = lv_btn_create(left);
    lv_obj_remove_style_all(btn_close);
    lv_obj_add_style(btn_close, &ui_style_btn_outline, 0);
    lv_obj_set_size(btn_close, ACTION_BTN_W, ACTION_BTN_H);
    lv_obj_add_event_cb(btn_close, banner_close_cb, LV_EVENT_CLICKED, NULL);
    lv_obj_t *lbl_close = lv_label_create(btn_close);
    lv_obj_set_style_text_font(lbl_close, &font_dmsans_17sb, 0);
    lv_label_set_text(lbl_close, UI_STR_WIFI_BANNER_CLOSE);
    lv_obj_center(lbl_close);

#if CONFIG_LV_USE_QRCODE
    lv_obj_t *qr_wrap = lv_obj_create(card);
    lv_obj_remove_style_all(qr_wrap);
    lv_obj_set_size(qr_wrap, QR_BOX_SIZE, QR_BOX_SIZE);
    lv_obj_set_style_bg_color(qr_wrap, lv_color_white(), 0);
    lv_obj_set_style_bg_opa(qr_wrap, LV_OPA_COVER, 0);
    lv_obj_set_style_radius(qr_wrap, 10, 0);
    lv_obj_set_style_pad_all(qr_wrap, 8, 0);
    lv_obj_clear_flag(qr_wrap, LV_OBJ_FLAG_SCROLLABLE | LV_OBJ_FLAG_CLICKABLE);

    lv_obj_t *qr = lv_qrcode_create(qr_wrap, QR_SIZE, lv_color_black(), lv_color_white());
    if (qr != NULL) {
        char payload[96];
        int n = snprintf(payload, sizeof(payload), "WIFI:T:WPA;S:%s;P:%s;;",
                         s_last_status.ap_ssid, s_last_status.ap_password);
        if (n > 0) {
            lv_qrcode_update(qr, payload, (uint32_t)n);
        }
        lv_obj_center(qr);
    }
#endif
}

/* ---- Forget Wi-Fi confirmation dialog (3 s long press, FR-23 / AC-17) ------------------------- */
static void forget_cancel_cb(lv_event_t *e)
{
    (void)e;
    close_forget_dialog();
}

static void forget_confirm_cb(lv_event_t *e)
{
    (void)e;
    close_forget_dialog();
    ESP_LOGI(TAG, "user confirmed forget Wi-Fi");
    (void)wifi_mgr_forget(); /* async < 1 ms dispatch to Core 0 */
}

static void open_forget_dialog(void)
{
    if (s_forget_backdrop != NULL) {
        return; /* single-instance guard */
    }
    close_toast();
    close_banner();

    s_forget_backdrop = lv_obj_create(lv_layer_top());
    lv_obj_remove_style_all(s_forget_backdrop);
    lv_obj_add_style(s_forget_backdrop, &ui_style_modal_backdrop, 0);
    lv_obj_set_size(s_forget_backdrop, LV_PCT(100), LV_PCT(100));
    lv_obj_set_pos(s_forget_backdrop, 0, 0);
    lv_obj_add_flag(s_forget_backdrop, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_clear_flag(s_forget_backdrop, LV_OBJ_FLAG_SCROLLABLE);

    lv_obj_t *card = lv_obj_create(s_forget_backdrop);
    lv_obj_remove_style_all(card);
    lv_obj_add_style(card, &ui_style_modal_card, 0);
    lv_obj_set_size(card, FORGET_CARD_W, FORGET_CARD_H);
    lv_obj_center(card);
    lv_obj_set_style_pad_all(card, 22, 0);
    lv_obj_clear_flag(card, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_flex_flow(card, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_flex_align(card, LV_FLEX_ALIGN_SPACE_BETWEEN, LV_FLEX_ALIGN_START,
                          LV_FLEX_ALIGN_START);

    lv_obj_t *title = lv_label_create(card);
    lv_obj_set_style_text_font(title, &font_dmsans_17sb, 0);
    lv_obj_set_style_text_color(title, lv_color_hex(UI_COLOR_TEXT_PRIMARY), 0);
    lv_label_set_text(title, UI_STR_WIFI_FORGET_TITLE);

    lv_obj_t *body = lv_label_create(card);
    lv_obj_set_style_text_font(body, &font_dmsans_15, 0);
    lv_obj_set_style_text_color(body, lv_color_hex(UI_COLOR_TEXT_SECONDARY), 0);
    lv_obj_set_width(body, LV_PCT(100));
    lv_label_set_long_mode(body, LV_LABEL_LONG_WRAP);
    lv_label_set_text(body, UI_STR_WIFI_FORGET_BODY);

    lv_obj_t *row = lv_obj_create(card);
    lv_obj_remove_style_all(row);
    lv_obj_add_style(row, &ui_style_plain, 0);
    lv_obj_set_size(row, LV_PCT(100), ACTION_BTN_H);
    lv_obj_clear_flag(row, LV_OBJ_FLAG_SCROLLABLE | LV_OBJ_FLAG_CLICKABLE);
    lv_obj_set_flex_flow(row, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(row, LV_FLEX_ALIGN_END, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_column(row, 12, 0);

    lv_obj_t *btn_cancel = lv_btn_create(row);
    lv_obj_remove_style_all(btn_cancel);
    lv_obj_add_style(btn_cancel, &ui_style_btn_outline, 0);
    lv_obj_set_size(btn_cancel, ACTION_BTN_W, ACTION_BTN_H);
    lv_obj_add_event_cb(btn_cancel, forget_cancel_cb, LV_EVENT_CLICKED, NULL);
    lv_obj_t *lbl_cancel = lv_label_create(btn_cancel);
    lv_obj_set_style_text_font(lbl_cancel, &font_dmsans_17sb, 0);
    lv_label_set_text(lbl_cancel, UI_STR_WIFI_FORGET_CANCEL);
    lv_obj_center(lbl_cancel);

    lv_obj_t *btn_confirm = lv_btn_create(row);
    lv_obj_remove_style_all(btn_confirm);
    lv_obj_add_style(btn_confirm, &ui_style_btn_danger, 0);
    lv_obj_set_size(btn_confirm, ACTION_BTN_W, ACTION_BTN_H);
    lv_obj_add_event_cb(btn_confirm, forget_confirm_cb, LV_EVENT_CLICKED, NULL);
    lv_obj_t *lbl_confirm = lv_label_create(btn_confirm);
    lv_obj_set_style_text_font(lbl_confirm, &font_dmsans_17sb, 0);
    lv_label_set_text(lbl_confirm, UI_STR_WIFI_FORGET_CONFIRM);
    lv_obj_center(lbl_confirm);
}

/* ---- Wi-Fi header icon input handling (short tap vs 3 s hold) --------------------------------- */
static void hold_timer_cb(lv_timer_t *t)
{
    (void)t;
    s_hold_timer = NULL; /* repeat_count=1 auto-deletes */
    s_long_fired = true;
    if (s_has_status && s_last_status.has_creds) {
        open_forget_dialog();
    }
}

static void wifi_btn_cb(lv_event_t *e)
{
    lv_event_code_t code = lv_event_get_code(e);
#if CONFIG_TEA_UI_FORCE_STATE == 0
    if (code == LV_EVENT_PRESSED) {
        s_long_fired = false;
        cancel_hold_timer();
        s_hold_timer = lv_timer_create(hold_timer_cb, HOLD_FORGET_MS, NULL);
        lv_timer_set_repeat_count(s_hold_timer, 1);
    } else if (code == LV_EVENT_RELEASED || code == LV_EVENT_PRESS_LOST) {
        cancel_hold_timer();
    } else if (code == LV_EVENT_CLICKED) {
        if (s_long_fired) {
            s_long_fired = false;
            return;
        }
        if (!s_has_status) {
            return;
        }
        switch (s_last_status.state) {
        case WIFI_MGR_STATE_AP_PROVISIONING:
        case WIFI_MGR_STATE_APSTA_FALLBACK:
            open_provisioning_banner();
            break;
        case WIFI_MGR_STATE_STA_CONNECTED:
            show_toast_connected();
            break;
        case WIFI_MGR_STATE_STA_CONNECTING:
        case WIFI_MGR_STATE_TESTING:
        default:
            show_toast_connecting();
            break;
        }
    }
#else
    (void)code;
#endif
}

/* ---- Header icon presentation (only on state change) ------------------------------------------ */
static void apply_icon(wifi_mgr_state_t state)
{
    if ((int)state == s_shown_state || s_icon_lbl == NULL) {
        return;
    }
    s_shown_state = (int)state;

    switch (state) {
    case WIFI_MGR_STATE_AP_PROVISIONING:
        set_blink(false);
        lv_label_set_text(s_icon_lbl, LV_SYMBOL_WIFI);
        lv_obj_set_style_text_color(s_icon_lbl, lv_color_hex(UI_COLOR_MUTED), 0);
        lv_obj_clear_flag(s_ap_badge, LV_OBJ_FLAG_HIDDEN);
        break;
    case WIFI_MGR_STATE_STA_CONNECTING:
    case WIFI_MGR_STATE_TESTING:
        lv_label_set_text(s_icon_lbl, LV_SYMBOL_WIFI);
        lv_obj_set_style_text_color(s_icon_lbl, lv_color_hex(UI_COLOR_TEXT_PRIMARY), 0);
        lv_obj_add_flag(s_ap_badge, LV_OBJ_FLAG_HIDDEN);
        set_blink(true);
        break;
    case WIFI_MGR_STATE_STA_CONNECTED:
        set_blink(false);
        lv_label_set_text(s_icon_lbl, LV_SYMBOL_WIFI);
        lv_obj_set_style_text_color(s_icon_lbl, lv_color_hex(UI_COLOR_OK), 0);
        lv_obj_add_flag(s_ap_badge, LV_OBJ_FLAG_HIDDEN);
        break;
    case WIFI_MGR_STATE_APSTA_FALLBACK:
        set_blink(false);
        lv_label_set_text(s_icon_lbl, LV_SYMBOL_WARNING);
        lv_obj_set_style_text_color(s_icon_lbl, lv_color_hex(UI_COLOR_WARN), 0);
        lv_obj_add_flag(s_ap_badge, LV_OBJ_FLAG_HIDDEN);
        break;
    default:
        break;
    }
}

/* ---- Public ----------------------------------------------------------------------------------- */
void ui_wifi_init(lv_obj_t *wifi_btn)
{
    s_wifi_btn = wifi_btn;
    s_icon_lbl = lv_obj_get_child(wifi_btn, 0);
    s_shown_state = -1;
    s_blinking = false;
    s_banner_auto_shown = false;
    s_has_status = false;

    s_ap_badge = lv_label_create(wifi_btn);
    lv_obj_set_style_text_font(s_ap_badge, &font_dmsans_12b, 0);
    lv_obj_set_style_text_color(s_ap_badge, lv_color_hex(UI_COLOR_MUTED), 0);
    lv_label_set_text(s_ap_badge, UI_STR_WIFI_AP_BADGE);
    lv_obj_align(s_ap_badge, LV_ALIGN_BOTTOM_RIGHT, -4, -4);
    lv_obj_add_flag(s_ap_badge, LV_OBJ_FLAG_HIDDEN);

    lv_obj_add_event_cb(wifi_btn, wifi_btn_cb, LV_EVENT_PRESSED, NULL);
    lv_obj_add_event_cb(wifi_btn, wifi_btn_cb, LV_EVENT_RELEASED, NULL);
    lv_obj_add_event_cb(wifi_btn, wifi_btn_cb, LV_EVENT_PRESS_LOST, NULL);
    lv_obj_add_event_cb(wifi_btn, wifi_btn_cb, LV_EVENT_CLICKED, NULL);
}

void ui_wifi_update(const wifi_mgr_status_t *st, bool got_ip_event)
{
    if (st == NULL) {
        return;
    }
    wifi_mgr_state_t prev_state = s_has_status ? s_last_status.state : st->state;
    bool banner_was_open = (s_banner_backdrop != NULL);

    s_last_status = *st;
    s_has_status = true;

    apply_icon(st->state);

#if CONFIG_TEA_UI_FORCE_STATE == 0
    if (st->state == WIFI_MGR_STATE_AP_PROVISIONING) {
        if (!s_banner_auto_shown && st->ap_ssid[0] != '\0') {
            s_banner_auto_shown = true;
            open_provisioning_banner();
        }
    } else {
        s_banner_auto_shown = false;
    }

    if (st->state == WIFI_MGR_STATE_STA_CONNECTED) {
        close_banner();
        if (got_ip_event &&
            (banner_was_open || prev_state == WIFI_MGR_STATE_TESTING ||
             prev_state == WIFI_MGR_STATE_AP_PROVISIONING ||
             prev_state == WIFI_MGR_STATE_APSTA_FALLBACK ||
             st->test_result == WIFI_MGR_TEST_SUCCESS)) {
            show_toast_connected();
        }
    }
#else
    (void)prev_state;
    (void)banner_was_open;
    (void)got_ip_event;
#endif
}
