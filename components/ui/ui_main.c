/*
 * Tea Timer main screen — Design B · Gece Ocağı (docs/design/ui-spec.md §1–§3, specs/004-main-screen/).
 *
 * Threading (constitution III): ui_main_create() runs under board_lvgl_lock(); everything else runs in
 * the LVGL task (button callbacks and one 250 ms lv_timer). State, countdown, progress and elapsed text
 * come only from brew_model (constitution II). Widgets are touched only when their value changes.
 */
#include <inttypes.h>
#include <stdatomic.h>
#include <stdio.h>
#include <time.h>

#include "esp_err.h"
#include "esp_event.h"
#include "esp_log.h"
#include "esp_timer.h"
#include "lvgl.h"

#include "brew_model.h"
#include "brew_timer.h"
#include "settings.h"
#include "time_sync.h"
#include "ui.h"
#include "ui_alerts.h"
#include "ui_assets.h"
#include "ui_settings_overlay.h"
#include "ui_strings.h"
#include "ui_theme.h"
#include "ui_wifi.h"
#include "wifi_mgr.h"

static const char *TAG = "ui";

#define N_STAGES UI_FOOTER_STAGES

/* ---- Layout (ui-spec §1, 800x480, padding 24) ------------------------------------------------- */
#define RING_X        34
#define RING_Y        63
#define RING_BOX      280
#define ARC_BOX       260   /* outer radius 130, width 12 -> centreline radius 124 */
#define ARC_W         12
#define RING_CX       (RING_X + RING_BOX / 2)
#define RING_CY       (RING_Y + RING_BOX / 2)
#define RING_R        124
#define ARC_SPAN      72
#define ARC_GAP_HALF  2     /* degrees left free at each end of a segment */
#define MARKER_D      22
#define HALO_D        180
#define BTN_Y         (RING_Y + RING_BOX + 22)
#define BTN_H         56
#define BTN_START_W   204
#define BTN_RESET_W   94
#define BTN_GAP       10
#define BTN_X         (RING_CX - (BTN_START_W + BTN_GAP + BTN_RESET_W) / 2)

#define COL_X         352
#define COL_W         424
#define COL_RIGHT     (COL_X + COL_W)
#define HEADER_TOP     24
#define HEADER_LINE_Y  86
#define ICON_W         48
#define ICON_H         56
#define ICON_EXT_CLICK 4
#define ICON_Y         (HEADER_LINE_Y - ICON_H)
#define CLOCK_BOX_W    150
#define TEXT_TOP       100
#define ROW_H         25
#define ROW_GAP       2
#define LIST_BOTTOM   456
#define LIST_TOP      (LIST_BOTTOM - N_STAGES * ROW_H - (N_STAGES - 1) * ROW_GAP)

/* ---- Widgets (file-static, constitution VI) ---------------------------------------------------- */
static lv_obj_t *s_arc[N_STAGES];
static lv_obj_t *s_marker;
static lv_obj_t *s_halo;
static lv_obj_t *s_image;
static lv_obj_t *s_btn_start;
static lv_obj_t *s_btn_start_label;
static lv_obj_t *s_btn_reset;

static lv_obj_t *s_weekday;
static lv_obj_t *s_date;
static lv_obj_t *s_clock;
static lv_obj_t *s_clock_sec;
static lv_obj_t *s_sound_icon_lbl;
static int s_sound_shown = -1;

static lv_obj_t *s_chip_icon;
static lv_obj_t *s_chip;
static lv_obj_t *s_title;
static lv_obj_t *s_desc;
static lv_obj_t *s_elapsed;
static lv_obj_t *s_next;

static lv_obj_t *s_row[N_STAGES];
static lv_obj_t *s_row_dot[N_STAGES];
static lv_obj_t *s_row_name[N_STAGES];
static lv_obj_t *s_row_offset[N_STAGES];
static lv_obj_t *s_row_time[N_STAGES];

/* ---- Settings & Net state (refreshed via atomic dirty flags, constitution III) ---------------- */
static brew_thresholds_t s_thr = BREW_THRESHOLDS_DEFAULT_INIT;
static atomic_bool s_thresholds_dirty;
static atomic_bool s_sound_dirty;
static atomic_bool s_net_dirty;
static atomic_bool s_net_got_ip;
static atomic_bool s_tz_dirty;

static void on_settings_event(void *arg, esp_event_base_t base, int32_t id, void *data)
{
    (void)arg;
    (void)base;
    (void)data;
    if (id == SETTINGS_EVENT_THRESHOLDS_CHANGED) {
        atomic_store(&s_thresholds_dirty, true);
    } else if (id == SETTINGS_EVENT_SOUND_CHANGED) {
        atomic_store(&s_sound_dirty, true);
    } else if (id == SETTINGS_EVENT_TZ_CHANGED) {
        atomic_store(&s_tz_dirty, true);
    }
}

static void on_time_event(void *arg, esp_event_base_t base, int32_t id, void *data)
{
    (void)arg;
    (void)base;
    (void)data;
    if (id == TIME_EVENT_TZ_CHANGED || id == TIME_EVENT_SYNCED) {
        atomic_store(&s_tz_dirty, true);
    }
}

static void on_net_event(void *arg, esp_event_base_t base, int32_t id, void *data)
{
    (void)arg;
    (void)base;
    (void)data;
    if (id == NET_EVENT_GOT_IP) {
        atomic_store(&s_net_got_ip, true);
    }
    atomic_store(&s_net_dirty, true);
}

static void apply_sound_icon(bool enabled)
{
    int v = enabled ? 1 : 0;
    if (v == s_sound_shown || s_sound_icon_lbl == NULL) {
        return;
    }
    lv_label_set_text(s_sound_icon_lbl, enabled ? LV_SYMBOL_VOLUME_MAX : LV_SYMBOL_MUTE);
    lv_obj_set_style_text_color(s_sound_icon_lbl,
                                lv_color_hex(enabled ? UI_COLOR_TEXT_SECONDARY : UI_COLOR_MUTED), 0);
    s_sound_shown = v;
}

static void gear_cb(lv_event_t *e)
{
    (void)e;
#if CONFIG_TEA_UI_FORCE_STATE == 0
    ui_settings_overlay_open();
#endif
}

static void sound_cb(lv_event_t *e)
{
    (void)e;
#if CONFIG_TEA_UI_FORCE_STATE == 0
    bool next = !settings_get_sound();
    if (settings_set_sound(next) == ESP_OK) {
        apply_sound_icon(next);
        ui_alerts_on_sound_changed(next);
    }
#endif
}

/* ---- Refresh cache (data-model RefreshCache) --------------------------------------------------- */
typedef enum { ROLE_FUTURE = 0, ROLE_CURRENT, ROLE_DONE, ROLE_UNSET } stage_role_t;

static struct {
    int state;
    int running;
    uint32_t elapsed_shown;
    uint32_t remaining_min;
    int marker_deg;
    uint16_t fill[N_STAGES];
    stage_role_t role[N_STAGES];
    int clock_synced;
    int64_t clock_sec;
    int64_t clock_min;
    int date_yday;
    int64_t stage_start_epoch;
    uint32_t stage_tz_gen;
} s_cache;

static uint32_t s_tz_gen;

static void cache_invalidate(void)
{
    s_cache.state = -1;
    s_cache.running = -1;
    s_cache.elapsed_shown = UINT32_MAX;
    s_cache.remaining_min = UINT32_MAX;
    s_cache.marker_deg = -1;
    s_cache.clock_synced = -1;
    s_cache.clock_sec = -1;
    s_cache.clock_min = -1;
    s_cache.date_yday = -1;
    s_cache.stage_start_epoch = -1;
    s_cache.stage_tz_gen = UINT32_MAX;
    for (int i = 0; i < N_STAGES; i++) {
        s_cache.fill[i] = UINT16_MAX;
        s_cache.role[i] = ROLE_UNSET;
    }
}

/* ---- Helpers ---------------------------------------------------------------------------------- */
static lv_obj_t *plain_box(lv_obj_t *parent)
{
    lv_obj_t *o = lv_obj_create(parent);
    lv_obj_remove_style_all(o);
    lv_obj_add_style(o, &ui_style_plain, 0);
    lv_obj_clear_flag(o, LV_OBJ_FLAG_SCROLLABLE | LV_OBJ_FLAG_CLICKABLE);
    return o;
}

static lv_obj_t *label(lv_obj_t *parent, const lv_font_t *font, uint32_t color, const char *text)
{
    lv_obj_t *l = lv_label_create(parent);
    lv_obj_set_style_text_font(l, font, 0);
    lv_obj_set_style_text_color(l, lv_color_hex(color), 0);
    lv_label_set_text(l, text);
    return l;
}

static lv_obj_t *icon_button(lv_obj_t *parent, lv_coord_t x, const char *glyph, uint32_t color)
{
    lv_obj_t *btn = lv_btn_create(parent);
    lv_obj_remove_style_all(btn);
    lv_obj_add_style(btn, &ui_style_icon_btn, 0);
    lv_obj_set_size(btn, ICON_W, ICON_H);
    lv_obj_set_ext_click_area(btn, ICON_EXT_CLICK); /* 56x64 touch target >= 56x56 (D3) */
    lv_obj_set_pos(btn, x, ICON_Y);
    lv_obj_t *l = label(btn, &font_icons_20, color, glyph);
    lv_obj_center(l);
    return btn;
}

/* Stage i is the time span of brew state BREWING + i. */
static brew_state_t stage_state(int i)
{
    return (brew_state_t)(BREW_BREWING + i);
}

/* ---- Build ------------------------------------------------------------------------------------ */
static void build_left(lv_obj_t *scr)
{
    for (int i = 0; i < N_STAGES; i++) {
        const ui_state_colors_t *c = ui_theme_state(stage_state(i));
        lv_obj_t *a = lv_arc_create(scr);
        lv_obj_remove_style_all(a);
        lv_obj_clear_flag(a, LV_OBJ_FLAG_CLICKABLE | LV_OBJ_FLAG_SCROLLABLE);
        lv_obj_set_size(a, ARC_BOX, ARC_BOX);
        lv_obj_set_pos(a, RING_CX - ARC_BOX / 2, RING_CY - ARC_BOX / 2);
        lv_obj_set_style_arc_width(a, ARC_W, LV_PART_MAIN);
        lv_obj_set_style_arc_color(a, lv_color_hex(c->dim), LV_PART_MAIN);
        lv_obj_set_style_arc_width(a, ARC_W, LV_PART_INDICATOR);
        lv_obj_set_style_arc_color(a, lv_color_hex(c->bar), LV_PART_INDICATOR);
        lv_arc_set_mode(a, LV_ARC_MODE_NORMAL);
        lv_arc_set_rotation(a, 0);
        int start = (270 + i * ARC_SPAN + ARC_GAP_HALF) % 360;
        int end = (270 + (i + 1) * ARC_SPAN - ARC_GAP_HALF) % 360;
        lv_arc_set_bg_angles(a, (uint16_t)start, (uint16_t)end);
        lv_arc_set_range(a, 0, 1000);
        lv_arc_set_value(a, 0);
        s_arc[i] = a;
    }

    s_halo = plain_box(scr);
    lv_obj_set_size(s_halo, HALO_D, HALO_D);
    lv_obj_set_pos(s_halo, RING_CX - HALO_D / 2, RING_CY - HALO_D / 2);
    lv_obj_set_style_radius(s_halo, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_style_bg_opa(s_halo, LV_OPA_COVER, 0);
    s_image = lv_img_create(s_halo);
    lv_img_set_src(s_image, &img_tea_idle);
    lv_obj_center(s_image);

    s_marker = plain_box(scr);
    lv_obj_set_size(s_marker, MARKER_D, MARKER_D);
    lv_obj_set_style_radius(s_marker, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_style_bg_color(s_marker, lv_color_hex(UI_COLOR_BG), 0);
    lv_obj_set_style_bg_opa(s_marker, LV_OPA_COVER, 0);
    lv_obj_set_style_border_width(s_marker, 4, 0);
    lv_obj_add_flag(s_marker, LV_OBJ_FLAG_HIDDEN);

    s_btn_start = lv_btn_create(scr);
    lv_obj_remove_style_all(s_btn_start);
    lv_obj_add_style(s_btn_start, &ui_style_btn_primary, 0);
    lv_obj_add_style(s_btn_start, &ui_style_btn_disabled, LV_STATE_DISABLED);
    lv_obj_set_size(s_btn_start, BTN_START_W, BTN_H);
    lv_obj_set_pos(s_btn_start, BTN_X, BTN_Y);
    s_btn_start_label = label(s_btn_start, &font_dmsans_17sb, UI_COLOR_BG, UI_STR_BTN_START);
    lv_obj_set_style_text_color(s_btn_start_label, lv_color_hex(UI_COLOR_FAINT), LV_STATE_DISABLED);
    lv_obj_center(s_btn_start_label);

    s_btn_reset = lv_btn_create(scr);
    lv_obj_remove_style_all(s_btn_reset);
    lv_obj_add_style(s_btn_reset, &ui_style_btn_outline, 0);
    lv_obj_add_style(s_btn_reset, &ui_style_btn_disabled, LV_STATE_DISABLED);
    lv_obj_set_size(s_btn_reset, BTN_RESET_W, BTN_H);
    lv_obj_set_pos(s_btn_reset, BTN_X + BTN_START_W + BTN_GAP, BTN_Y);
    lv_obj_t *lr = label(s_btn_reset, &font_dmsans_17sb, UI_COLOR_TEXT_PRIMARY, UI_STR_BTN_RESET);
    lv_obj_set_style_text_color(lr, lv_color_hex(UI_COLOR_FAINT), LV_STATE_DISABLED);
    lv_obj_center(lr);
}

static void build_header(lv_obj_t *scr)
{
    s_weekday = label(scr, &font_dmsans_14, UI_COLOR_MUTED, UI_STR_WEEKDAY_UNSYNCED);
    lv_obj_set_pos(s_weekday, COL_X, HEADER_TOP);

    s_date = label(scr, &font_dmsans_17sb, UI_COLOR_TEXT_PRIMARY, UI_STR_DATE_UNSYNCED);
    lv_obj_set_pos(s_date, COL_X, HEADER_TOP + 22);

    /* Right-aligned clock container: HH:MM (DM Mono 40) + small :SS (DM Mono 16, hidden unsynced). */
    lv_obj_t *clock_box = plain_box(scr);
    lv_obj_set_size(clock_box, CLOCK_BOX_W, 46);
    lv_obj_set_pos(clock_box, COL_RIGHT - CLOCK_BOX_W, HEADER_LINE_Y - 12 - 44);
    lv_obj_set_flex_flow(clock_box, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(clock_box, LV_FLEX_ALIGN_END, LV_FLEX_ALIGN_END, LV_FLEX_ALIGN_END);
    lv_obj_set_style_pad_column(clock_box, 2, 0);

    s_clock = label(clock_box, &font_dmmono_40, UI_COLOR_TEXT_PRIMARY, UI_STR_CLOCK_UNSYNCED);
    s_clock_sec = label(clock_box, &font_dmmono_16, UI_COLOR_MUTED, "");
    lv_obj_set_style_pad_bottom(s_clock_sec, 6, 0);
    lv_obj_add_flag(s_clock_sec, LV_OBJ_FLAG_HIDDEN);

    /* gear (slice 04 overlay) - sound (slice 05 mute) - Wi-Fi (slice 06), left of the clock (D3) */
    const lv_coord_t wifi_x = COL_RIGHT - CLOCK_BOX_W - 4 - ICON_W;
    lv_obj_t *gear = icon_button(scr, wifi_x - 2 * ICON_W, LV_SYMBOL_SETTINGS, UI_COLOR_TEXT_SECONDARY);
    lv_obj_add_event_cb(gear, gear_cb, LV_EVENT_CLICKED, NULL);
    lv_obj_t *sound = icon_button(scr, wifi_x - ICON_W, LV_SYMBOL_VOLUME_MAX, UI_COLOR_TEXT_SECONDARY);
    s_sound_icon_lbl = lv_obj_get_child(sound, 0);
    s_sound_shown = -1;
    apply_sound_icon(settings_get_sound());
    lv_obj_add_event_cb(sound, sound_cb, LV_EVENT_CLICKED, NULL);
    lv_obj_t *wifi = icon_button(scr, wifi_x, LV_SYMBOL_WIFI, UI_COLOR_MUTED);
    ui_wifi_init(wifi);

    lv_obj_t *line = plain_box(scr);
    lv_obj_set_size(line, COL_W, 1);
    lv_obj_set_pos(line, COL_X, HEADER_LINE_Y);
    lv_obj_set_style_bg_color(line, lv_color_hex(UI_COLOR_LINE), 0);
    lv_obj_set_style_bg_opa(line, LV_OPA_COVER, 0);
}

static void build_text(lv_obj_t *scr)
{
    lv_obj_t *col = plain_box(scr);
    lv_obj_set_pos(col, COL_X, TEXT_TOP);
    lv_obj_set_size(col, COL_W, LIST_TOP - TEXT_TOP - 6);
    lv_obj_set_flex_flow(col, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_style_pad_row(col, 6, 0);

    lv_obj_t *chip_row = plain_box(col);
    lv_obj_set_size(chip_row, COL_W, LV_SIZE_CONTENT);
    lv_obj_set_flex_flow(chip_row, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(chip_row, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_column(chip_row, 8, 0);
    s_chip_icon = label(chip_row, &font_icons_20, UI_COLOR_DANGER, LV_SYMBOL_WARNING);
    lv_obj_add_flag(s_chip_icon, LV_OBJ_FLAG_HIDDEN);
    s_chip = label(chip_row, &font_dmsans_12b, UI_COLOR_TEXT_PRIMARY, "");
    lv_obj_set_style_text_letter_space(s_chip, 2, 0);

    s_title = label(col, &font_dmsans_31b, UI_COLOR_TEXT_PRIMARY, "");

    s_desc = label(col, &font_dmsans_15, UI_COLOR_TEXT_SECONDARY, "");
    lv_obj_set_width(s_desc, COL_W);
    lv_label_set_long_mode(s_desc, LV_LABEL_LONG_WRAP);
    lv_obj_set_style_text_line_space(s_desc, 3, 0);

    lv_obj_t *elapsed_row = plain_box(col);
    lv_obj_set_size(elapsed_row, COL_W, LV_SIZE_CONTENT);
    lv_obj_set_flex_flow(elapsed_row, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(elapsed_row, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_END, LV_FLEX_ALIGN_END);
    lv_obj_set_style_pad_column(elapsed_row, 10, 0);
    lv_obj_set_style_pad_top(elapsed_row, 6, 0);
    s_elapsed = label(elapsed_row, &font_dmmono_46, UI_COLOR_FAINT, "00:00");
    lv_obj_t *suffix = label(elapsed_row, &font_dmsans_14, UI_COLOR_MUTED, UI_STR_ELAPSED_SUFFIX);
    lv_obj_set_style_pad_bottom(suffix, 8, 0);

    s_next = label(col, &font_dmsans_14, UI_COLOR_TEXT_SECONDARY, "");
    lv_obj_set_width(s_next, COL_W);
    lv_label_set_long_mode(s_next, LV_LABEL_LONG_WRAP);
}

static void build_list(lv_obj_t *scr)
{
    const uint32_t start[N_STAGES] = { 0u, s_thr.t_fresh_s, s_thr.t_perfect_s, s_thr.t_over_s, s_thr.t_spoiled_s };
    for (int i = 0; i < N_STAGES; i++) {
        const ui_state_colors_t *c = ui_theme_state(stage_state(i));
        lv_obj_t *row = plain_box(scr);
        lv_obj_set_size(row, COL_W, ROW_H);
        lv_obj_set_pos(row, COL_X, LIST_TOP + i * (ROW_H + ROW_GAP));
        lv_obj_set_style_radius(row, 8, 0);
        lv_obj_set_style_bg_color(row, lv_color_hex(UI_COLOR_ROW_HI), 0);
        lv_obj_set_style_bg_opa(row, LV_OPA_TRANSP, 0);
        lv_obj_set_style_pad_hor(row, 10, 0);
        lv_obj_set_style_pad_column(row, 10, 0);
        lv_obj_set_flex_flow(row, LV_FLEX_FLOW_ROW);
        lv_obj_set_flex_align(row, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);

        lv_obj_t *dot = plain_box(row);
        lv_obj_set_size(dot, 10, 10);
        lv_obj_set_style_radius(dot, LV_RADIUS_CIRCLE, 0);
        lv_obj_set_style_border_width(dot, 2, 0);
        lv_obj_set_style_border_color(dot, lv_color_hex(c->bar), 0);
        lv_obj_set_style_bg_color(dot, lv_color_hex(c->bar), 0);
        lv_obj_set_style_bg_opa(dot, LV_OPA_TRANSP, 0);

        lv_obj_t *name = label(row, &font_dmsans_14, UI_COLOR_MUTED, ui_str_stage[i]);
        lv_obj_set_flex_grow(name, 1);

        lv_obj_t *offset = label(row, &font_dmmono_14, UI_COLOR_MUTED, "");
        lv_label_set_text_fmt(offset, UI_STR_OFFSET_FMT, (unsigned)(start[i] / 60u));

        lv_obj_t *time = label(row, &font_dmmono_14, UI_COLOR_MUTED, UI_STR_NO_TIME);
        lv_obj_set_width(time, 50);
        lv_obj_set_style_text_align(time, LV_TEXT_ALIGN_RIGHT, 0);

        s_row[i] = row;
        s_row_dot[i] = dot;
        s_row_name[i] = name;
        s_row_offset[i] = offset;
        s_row_time[i] = time;
    }
}

/* ---- Presentation ----------------------------------------------------------------------------- */
static const lv_img_dsc_t *image_for(brew_state_t s)
{
    switch (s) {
    case BREW_BREWING:
        return &img_tea_brewing;
    case BREW_FRESH:
    case BREW_PERFECT:
    case BREW_OVER:
        return &img_tea_ready;
    case BREW_SPOILED:
        return &img_tea_spoiled;
    default:
        return &img_tea_idle;
    }
}

/* Everything that depends only on the state (data-model per-state table). */
static void apply_state(brew_state_t s)
{
    const ui_state_colors_t *c = ui_theme_state(s);
    lv_img_set_src(s_image, image_for(s));
    lv_obj_set_style_bg_color(s_halo, lv_color_hex(c->halo), 0);

    if (s == BREW_SPOILED) {
        lv_obj_clear_flag(s_chip_icon, LV_OBJ_FLAG_HIDDEN);
    } else {
        lv_obj_add_flag(s_chip_icon, LV_OBJ_FLAG_HIDDEN);
    }
    lv_label_set_text(s_chip, ui_str_chip[s]);
    lv_obj_set_style_text_color(s_chip, ui_theme_chip_color(s), 0);
    lv_label_set_text(s_title, ui_str_title[s]);
    lv_obj_set_style_text_color(s_title, lv_color_hex(c->text), 0);
    lv_label_set_text(s_desc, ui_str_desc[s]);

    lv_obj_set_style_bg_color(s_btn_start, lv_color_hex(c->bar), 0);
    lv_obj_set_style_text_color(s_btn_start_label, lv_color_hex(c->btn_text), 0);
    lv_obj_set_style_border_color(s_marker, lv_color_hex(c->bar), 0);
    lv_obj_set_style_text_color(s_elapsed, lv_color_hex(s == BREW_IDLE ? UI_COLOR_FAINT : UI_COLOR_TEXT_PRIMARY), 0);
}

static void apply_running(bool running)
{
    if (running) {
        lv_obj_add_state(s_btn_start, LV_STATE_DISABLED);
        lv_obj_clear_state(s_btn_reset, LV_STATE_DISABLED);
        lv_obj_clear_flag(s_marker, LV_OBJ_FLAG_HIDDEN);
    } else {
        lv_obj_clear_state(s_btn_start, LV_STATE_DISABLED);
        lv_obj_add_state(s_btn_reset, LV_STATE_DISABLED);
        lv_obj_add_flag(s_marker, LV_OBJ_FLAG_HIDDEN);
    }
}

static void apply_row_role(int i, stage_role_t role)
{
    const ui_state_colors_t *c = ui_theme_state(stage_state(i));
    bool filled = (role != ROLE_FUTURE);
    lv_obj_set_style_bg_opa(s_row_dot[i], filled ? LV_OPA_COVER : LV_OPA_TRANSP, 0);
    lv_obj_set_style_bg_opa(s_row[i], role == ROLE_CURRENT ? LV_OPA_COVER : LV_OPA_TRANSP, 0);
    switch (role) {
    case ROLE_CURRENT:
        lv_obj_set_style_text_font(s_row_name[i], &font_dmsans_14b, 0);
        lv_obj_set_style_text_color(s_row_name[i], lv_color_hex(c->text), 0);
        lv_label_set_text(s_row_offset[i], UI_STR_NOW);
        lv_obj_set_style_text_color(s_row_time[i], lv_color_hex(UI_COLOR_TEXT_PRIMARY), 0);
        break;
    case ROLE_DONE:
        lv_obj_set_style_text_font(s_row_name[i], &font_dmsans_14, 0);
        lv_obj_set_style_text_color(s_row_name[i], lv_color_hex(UI_COLOR_TEXT_DONE), 0);
        break;
    default:
        lv_obj_set_style_text_font(s_row_name[i], &font_dmsans_14, 0);
        lv_obj_set_style_text_color(s_row_name[i], lv_color_hex(UI_COLOR_MUTED), 0);
        break;
    }
    if (role != ROLE_CURRENT) {
        const uint32_t start[N_STAGES] = { 0u, s_thr.t_fresh_s, s_thr.t_perfect_s, s_thr.t_over_s, s_thr.t_spoiled_s };
        lv_label_set_text_fmt(s_row_offset[i], UI_STR_OFFSET_FMT, (unsigned)(start[i] / 60u));
        lv_obj_set_style_text_color(s_row_time[i], lv_color_hex(role == ROLE_DONE ? UI_COLOR_TEXT_SECONDARY : UI_COLOR_MUTED), 0);
    }
}

static void place_marker(int deg)
{
    /* deg clockwise from 12 o'clock; lv_trigo_sin returns value * LV_TRIGO_SIN_MAX */
    int32_t sx = lv_trigo_sin((int16_t)deg);
    int32_t cy = lv_trigo_cos((int16_t)deg);
    lv_coord_t x = (lv_coord_t)(RING_CX + (RING_R * sx) / LV_TRIGO_SIN_MAX - MARKER_D / 2);
    lv_coord_t y = (lv_coord_t)(RING_CY - (RING_R * cy) / LV_TRIGO_SIN_MAX - MARKER_D / 2);
    lv_obj_set_pos(s_marker, x, y);
}

/* ---- Inputs: live or forced (debug) ------------------------------------------------------------ */
static void read_inputs(bool *running, uint32_t *elapsed)
{
#if CONFIG_TEA_UI_FORCE_STATE > 0
    /* Sample elapsed in the middle of the forced state (research R8). */
    const uint32_t mid[BREW_STATE_COUNT] = {
        0u,
        s_thr.t_fresh_s / 2u,
        (s_thr.t_fresh_s + s_thr.t_perfect_s) / 2u,
        (s_thr.t_perfect_s + s_thr.t_over_s) / 2u,
        (s_thr.t_over_s + s_thr.t_spoiled_s) / 2u,
        s_thr.t_spoiled_s + s_thr.t_spoiled_s / 10u,
    };
    int forced = CONFIG_TEA_UI_FORCE_STATE - 1;
    *running = (forced != BREW_IDLE);
    *elapsed = mid[forced];
#else
    *running = brew_timer_running();
    *elapsed = brew_timer_elapsed_s();
    if (*running && CONFIG_TEA_UI_ELAPSED_OFFSET_S > 0) {
        uint32_t off = (uint32_t)CONFIG_TEA_UI_ELAPSED_OFFSET_S;
        *elapsed = (*elapsed > UINT32_MAX - off) ? UINT32_MAX : *elapsed + off;
    }
#endif
}

/* ---- Clock & stage schedule refresh (FR-15, FR-17, FR-18, D8, D11) ---------------------------- */
static void refresh_clock(bool tz_changed)
{
    bool valid = time_sync_is_valid();
    if (!valid) {
        if (s_cache.clock_synced != 0) {
            lv_label_set_text(s_weekday, UI_STR_WEEKDAY_UNSYNCED);
            lv_label_set_text(s_date, UI_STR_DATE_UNSYNCED);
            lv_label_set_text(s_clock, UI_STR_CLOCK_UNSYNCED);
            lv_obj_add_flag(s_clock_sec, LV_OBJ_FLAG_HIDDEN);
            s_cache.clock_synced = 0;
            s_cache.clock_sec = -1;
            s_cache.clock_min = -1;
            s_cache.date_yday = -1;
        }
        return;
    }

    time_t now = time(NULL);
    int64_t now_s = (int64_t)now;
    if (!tz_changed && s_cache.clock_synced == 1 && now_s == s_cache.clock_sec) {
        return;
    }

    struct tm lt;
    localtime_r(&now, &lt);

    if (s_cache.clock_synced != 1) {
        lv_obj_clear_flag(s_clock_sec, LV_OBJ_FLAG_HIDDEN);
    }
    lv_label_set_text_fmt(s_clock_sec, UI_STR_CLOCK_SEC_FMT, lt.tm_sec);
    s_cache.clock_sec = now_s;

    int64_t cur_min = now_s / 60LL;
    if (tz_changed || s_cache.clock_synced != 1 || cur_min != s_cache.clock_min) {
        lv_label_set_text_fmt(s_clock, UI_STR_CLOCK_HM_FMT, lt.tm_hour, lt.tm_min);
        s_cache.clock_min = cur_min;
    }

    int yday_key = (lt.tm_year + 1900) * 400 + lt.tm_yday;
    if (tz_changed || s_cache.clock_synced != 1 || yday_key != s_cache.date_yday) {
        int wday = (lt.tm_wday >= 0 && lt.tm_wday < 7) ? lt.tm_wday : 0;
        int mon = (lt.tm_mon >= 0 && lt.tm_mon < 12) ? lt.tm_mon : 0;
        lv_label_set_text(s_weekday, ui_str_weekday[wday]);
        lv_label_set_text_fmt(s_date, UI_STR_DATE_FMT, lt.tm_mday, ui_str_month[mon],
                              lt.tm_year + 1900);
        s_cache.date_yday = yday_key;
    }

    s_cache.clock_synced = 1;
}

static void refresh_stage_times(bool running, bool force)
{
    int64_t start_ep = 0;
#if CONFIG_TEA_UI_FORCE_STATE == 0
    if (running && time_sync_is_valid()) {
        start_ep = brew_timer_start_epoch();
    }
#else
    (void)running;
#endif
    if (!force && start_ep == s_cache.stage_start_epoch && s_tz_gen == s_cache.stage_tz_gen) {
        return;
    }

    if (start_ep > 0) {
        const uint32_t offs[N_STAGES] = {
            0u, s_thr.t_fresh_s, s_thr.t_perfect_s, s_thr.t_over_s, s_thr.t_spoiled_s
        };
        for (int i = 0; i < N_STAGES; i++) {
            time_t ts = (time_t)(start_ep + (int64_t)offs[i]);
            struct tm lt;
            localtime_r(&ts, &lt);
            lv_label_set_text_fmt(s_row_time[i], UI_STR_CLOCK_HM_FMT, lt.tm_hour, lt.tm_min);
        }
    } else {
        for (int i = 0; i < N_STAGES; i++) {
            lv_label_set_text(s_row_time[i], UI_STR_NO_TIME);
        }
    }
    s_cache.stage_start_epoch = start_ep;
    s_cache.stage_tz_gen = s_tz_gen;
}

/* ---- Refresh ---------------------------------------------------------------------------------- */
static void ui_refresh(bool force)
{
    if (force) {
        cache_invalidate();
    }
    bool running;
    uint32_t elapsed;
    read_inputs(&running, &elapsed);
    brew_state_t state = brew_state_for(running, elapsed, &s_thr);
#if CONFIG_TEA_UI_FORCE_STATE == 0
    ui_alerts_on_state(state);
#endif
    refresh_clock(force);
    refresh_stage_times(running, force);

    if ((int)state != s_cache.state) {
        apply_state(state);
        s_cache.state = (int)state;
        s_cache.remaining_min = UINT32_MAX; /* next text depends on the state */
    }
    if ((int)running != s_cache.running) {
        apply_running(running);
        s_cache.running = (int)running;
    }

    /* Elapsed text (FR-004): only when the displayed second changes. */
    uint32_t shown = running ? elapsed : 0u;
    if (shown != s_cache.elapsed_shown) {
        char buf[BREW_ELAPSED_TEXT_MAX];
        brew_format_elapsed(shown, buf, sizeof buf);
        lv_label_set_text(s_elapsed, buf);
        s_cache.elapsed_shown = shown;
    }

    /* Next line (FR-005, D7). */
    uint32_t remaining = 0;
    uint32_t minutes = UINT32_MAX - 1u; /* sentinel for idle / spoiled */
    if (brew_time_to_next(running, elapsed, &s_thr, &remaining, NULL)) {
        minutes = brew_remaining_minutes_ceil(remaining);
    }
    if (minutes != s_cache.remaining_min) {
        if (!running) {
            lv_label_set_text(s_next, UI_STR_IDLE_HINT);
        } else if (state == BREW_SPOILED) {
            lv_label_set_text(s_next, UI_STR_NEXT_SPOILED);
        } else if (minutes == 0u) {
            lv_label_set_text(s_next, ui_str_next_under_minute[state]);
        } else {
            lv_label_set_text_fmt(s_next, ui_str_next_fmt[state], (unsigned)minutes);
        }
        s_cache.remaining_min = minutes;
    }

    /* Ring arcs and stage list (FR-006, data-model Stage rules). */
    uint16_t permille = brew_stage_progress_permille(running, elapsed, &s_thr);
    int current = running ? (int)state - (int)BREW_BREWING : -1; /* 0..4 or -1 when idle */
    for (int i = 0; i < N_STAGES; i++) {
        stage_role_t role = ROLE_FUTURE;
        uint16_t fill = 0;
        if (current >= 0 && i < current) {
            role = ROLE_DONE;
            fill = 1000;
        } else if (i == current) {
            role = ROLE_CURRENT;
            fill = (i == N_STAGES - 1) ? 1000 : permille;
        }
        if (fill != s_cache.fill[i]) {
            lv_arc_set_value(s_arc[i], (int16_t)fill);
            s_cache.fill[i] = fill;
        }
        if (role != s_cache.role[i]) {
            apply_row_role(i, role);
            s_cache.role[i] = role;
        }
    }

    /* Marker at the overall position (stage index + progress) / 5 of the ring. */
    if (running) {
        uint32_t pos = (uint32_t)(current < 0 ? 0 : current) * 1000u + (current == N_STAGES - 1 ? 1000u : permille);
        int deg = (int)((pos * ARC_SPAN) / 1000u) % 360;
        if (deg != s_cache.marker_deg) {
            place_marker(deg);
            s_cache.marker_deg = deg;
        }
    }
}

#if CONFIG_TEA_UI_PERF_LOG
static int64_t s_perf_max;
static int64_t s_perf_sum;
static uint32_t s_perf_n;
static int64_t s_perf_last_log;
static int64_t s_perf_last_tick_us;
static int64_t s_perf_max_stall_ms;
#endif

static void refresh_timer_cb(lv_timer_t *t)
{
    (void)t;
    if (atomic_exchange(&s_sound_dirty, false)) {
        bool snd = settings_get_sound();
        apply_sound_icon(snd);
        ui_alerts_on_sound_changed(snd);
    }
    bool dirty = atomic_exchange(&s_thresholds_dirty, false);
    if (dirty) {
        settings_get_thresholds(&s_thr);
        ESP_LOGI(TAG, "reloaded thresholds %" PRIu32 "/%" PRIu32 "/%" PRIu32 "/%" PRIu32 " s",
                 s_thr.t_fresh_s, s_thr.t_perfect_s, s_thr.t_over_s, s_thr.t_spoiled_s);
    }
    bool tz_dirty = atomic_exchange(&s_tz_dirty, false);
    if (tz_dirty) {
        s_tz_gen++;
        refresh_clock(true);
    }
    bool net_dirty = atomic_exchange(&s_net_dirty, false);
    bool got_ip = atomic_exchange(&s_net_got_ip, false);
    if (net_dirty || got_ip) {
        wifi_mgr_status_t wst;
        wifi_mgr_get_status(&wst);
        ui_wifi_update(&wst, got_ip);
    }
#if CONFIG_TEA_UI_PERF_LOG
    int64_t t0 = esp_timer_get_time();
    if (s_perf_last_tick_us > 0) {
        int64_t gap_ms = (t0 - s_perf_last_tick_us) / 1000LL;
        int64_t stall_ms = (gap_ms > 250LL) ? (gap_ms - 250LL) : 0LL;
        if (stall_ms > s_perf_max_stall_ms) {
            s_perf_max_stall_ms = stall_ms;
        }
    }
    s_perf_last_tick_us = t0;
    ui_refresh(dirty);
    int64_t dt = esp_timer_get_time() - t0;
    s_perf_sum += dt;
    s_perf_n++;
    if (dt > s_perf_max) {
        s_perf_max = dt;
    }
    if (t0 - s_perf_last_log >= 60 * 1000000LL) {
        ESP_LOGI(TAG, "refresh max %" PRId64 " us avg %" PRId64 " us max_stall %" PRId64 " ms (n=%" PRIu32 ")",
                 s_perf_max, s_perf_n ? s_perf_sum / s_perf_n : 0, s_perf_max_stall_ms, s_perf_n);
        s_perf_max = 0;
        s_perf_sum = 0;
        s_perf_n = 0;
        s_perf_max_stall_ms = 0;
        s_perf_last_log = t0;
    }
#else
    ui_refresh(dirty);
#endif
}

/* ---- Buttons (FR-003, research R8) ------------------------------------------------------------ */
static void start_cb(lv_event_t *e)
{
    (void)e;
#if CONFIG_TEA_UI_FORCE_STATE == 0
    if (!brew_timer_running()) {
        brew_timer_start();
        ui_refresh(true);
    }
#endif
}

static void reset_cb(lv_event_t *e)
{
    (void)e;
#if CONFIG_TEA_UI_FORCE_STATE == 0
    if (brew_timer_running()) {
        brew_timer_reset();
        ui_alerts_stop();
        ui_refresh(true);
    }
#endif
}

/* ---- First frame log (contract U6) ------------------------------------------------------------ */
static void first_frame_cb(lv_event_t *e)
{
    ESP_LOGI(TAG, "first frame at %" PRId64 " ms", esp_timer_get_time() / 1000);
    lv_obj_remove_event_cb(lv_event_get_current_target(e), first_frame_cb);
}

#if CONFIG_TEA_UI_GLYPH_TEST
static void build_glyph_test(lv_obj_t *scr)
{
    static const lv_font_t *const fonts[] = { &font_dmsans_12b, &font_dmsans_14, &font_dmsans_14b,
                                              &font_dmsans_15, &font_dmsans_17sb, &font_dmsans_31b,
                                              &font_dmmono_14 };
    lv_obj_t *box = plain_box(scr);
    lv_obj_set_pos(box, COL_X, LIST_TOP - 120);
    lv_obj_set_size(box, COL_W, 260);
    lv_obj_set_style_bg_color(box, lv_color_hex(UI_COLOR_CARD), 0);
    lv_obj_set_style_bg_opa(box, LV_OPA_COVER, 0);
    lv_obj_set_flex_flow(box, LV_FLEX_FLOW_COLUMN);
    for (size_t i = 0; i < sizeof fonts / sizeof fonts[0]; i++) {
        label(box, fonts[i], UI_COLOR_TEXT_PRIMARY, UI_STR_GLYPH_TEST);
    }
}
#endif

/* ---- Public ----------------------------------------------------------------------------------- */
void ui_main_create(void)
{
    settings_get_thresholds(&s_thr);
    if (!brew_thresholds_valid(&s_thr)) {
        ESP_LOGE(TAG, "invalid thresholds (check %d)", (int)brew_thresholds_check(&s_thr));
    }
    ESP_LOGI(TAG, "thresholds %" PRIu32 "/%" PRIu32 "/%" PRIu32 "/%" PRIu32 " s",
             s_thr.t_fresh_s, s_thr.t_perfect_s, s_thr.t_over_s, s_thr.t_spoiled_s);

    atomic_init(&s_thresholds_dirty, false);
    atomic_init(&s_sound_dirty, false);
    atomic_init(&s_net_dirty, false);
    atomic_init(&s_net_got_ip, false);
    atomic_init(&s_tz_dirty, false);
    ESP_ERROR_CHECK(esp_event_handler_register(SETTINGS_EVENT, ESP_EVENT_ANY_ID, on_settings_event, NULL));
    ESP_ERROR_CHECK(esp_event_handler_register(NET_EVENT, ESP_EVENT_ANY_ID, on_net_event, NULL));
    ESP_ERROR_CHECK(esp_event_handler_register(TIME_EVENT, ESP_EVENT_ANY_ID, on_time_event, NULL));

    ui_theme_init();

    lv_obj_t *scr = lv_scr_act();
    lv_obj_clean(scr);
    lv_obj_add_style(scr, &ui_style_screen, 0);
    lv_obj_clear_flag(scr, LV_OBJ_FLAG_SCROLLABLE);

    build_left(scr);
    build_header(scr);
    build_text(scr);
    build_list(scr);
#if CONFIG_TEA_UI_GLYPH_TEST
    build_glyph_test(scr);
#endif

    lv_obj_add_event_cb(s_btn_start, start_cb, LV_EVENT_CLICKED, NULL);
    lv_obj_add_event_cb(s_btn_reset, reset_cb, LV_EVENT_CLICKED, NULL);

    ui_refresh(true);
    lv_timer_create(refresh_timer_cb, 250, NULL);

    lv_obj_add_event_cb(scr, first_frame_cb, LV_EVENT_DRAW_POST_END, NULL);
}
