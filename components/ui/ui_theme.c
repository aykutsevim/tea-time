/*
 * Colour tokens and shared styles — Design B · Gece Ocağı (docs/design/ui-spec.md §3).
 */
#include "ui_theme.h"

static const ui_state_colors_t s_state_colors[BREW_STATE_COUNT] = {
    /*                 bar       dim       text      halo      btn_text */
    [BREW_IDLE] = { 0x8C8178, 0x2C2622, 0xE6DCD2, 0x211B17, 0x15110E },
    [BREW_BREWING] = { 0xE9A64A, 0x3B2C1C, 0xF2B866, 0x2A2017, 0x15110E },
    [BREW_FRESH] = { 0xF07F3C, 0x3C2519, 0xF6955A, 0x2B1C15, 0x15110E },
    [BREW_PERFECT] = { 0xE8414A, 0x3A1C1D, 0xF0646B, 0x2B1617, 0x15110E },
    [BREW_OVER] = { 0xB8485C, 0x321D22, 0xE07D90, 0x26171B, 0xFFFFFF },
    [BREW_SPOILED] = { 0x8C7A70, 0x2B2522, 0xF3ECE4, 0x3A1D1F, 0x15110E },
};

lv_style_t ui_style_screen;
lv_style_t ui_style_plain;
lv_style_t ui_style_btn_primary;
lv_style_t ui_style_btn_outline;
lv_style_t ui_style_btn_disabled;
lv_style_t ui_style_icon_btn;
lv_style_t ui_style_modal_backdrop;
lv_style_t ui_style_modal_card;
lv_style_t ui_style_btn_spinner;
lv_style_t ui_style_btn_spinner_pressed;
lv_style_t ui_style_switch_main;
lv_style_t ui_style_switch_ind;
lv_style_t ui_style_switch_knob;
lv_style_t ui_style_toast_catcher;
lv_style_t ui_style_toast_banner;
lv_style_t ui_style_wifi_toast;
lv_style_t ui_style_btn_danger;

const ui_state_colors_t *ui_theme_state(brew_state_t s)
{
    if ((unsigned)s >= (unsigned)BREW_STATE_COUNT) {
        s = BREW_IDLE;
    }
    return &s_state_colors[s];
}

lv_color_t ui_theme_chip_color(brew_state_t s)
{
    if (s == BREW_SPOILED) {
        return lv_color_hex(UI_COLOR_DANGER);
    }
    return lv_color_hex(ui_theme_state(s)->text);
}

void ui_theme_init(void)
{
    lv_style_init(&ui_style_screen);
    lv_style_set_bg_color(&ui_style_screen, lv_color_hex(UI_COLOR_BG));
    lv_style_set_bg_opa(&ui_style_screen, LV_OPA_COVER);
    lv_style_set_text_color(&ui_style_screen, lv_color_hex(UI_COLOR_TEXT_PRIMARY));

    lv_style_init(&ui_style_plain);
    lv_style_set_bg_opa(&ui_style_plain, LV_OPA_TRANSP);
    lv_style_set_border_width(&ui_style_plain, 0);
    lv_style_set_pad_all(&ui_style_plain, 0);
    lv_style_set_radius(&ui_style_plain, 0);
    lv_style_set_shadow_width(&ui_style_plain, 0);

    lv_style_init(&ui_style_btn_primary);
    lv_style_set_radius(&ui_style_btn_primary, 14);
    lv_style_set_bg_opa(&ui_style_btn_primary, LV_OPA_COVER);
    lv_style_set_border_width(&ui_style_btn_primary, 0);
    lv_style_set_shadow_width(&ui_style_btn_primary, 0);

    lv_style_init(&ui_style_btn_outline);
    lv_style_set_radius(&ui_style_btn_outline, 14);
    lv_style_set_bg_opa(&ui_style_btn_outline, LV_OPA_TRANSP);
    lv_style_set_border_width(&ui_style_btn_outline, 2);
    lv_style_set_border_color(&ui_style_btn_outline, lv_color_hex(UI_COLOR_OUTLINE));
    lv_style_set_text_color(&ui_style_btn_outline, lv_color_hex(UI_COLOR_TEXT_PRIMARY));
    lv_style_set_shadow_width(&ui_style_btn_outline, 0);

    lv_style_init(&ui_style_btn_disabled);
    lv_style_set_bg_color(&ui_style_btn_disabled, lv_color_hex(UI_COLOR_OUTLINE));
    lv_style_set_bg_opa(&ui_style_btn_disabled, LV_OPA_COVER);
    lv_style_set_border_color(&ui_style_btn_disabled, lv_color_hex(UI_COLOR_OUTLINE));
    lv_style_set_text_color(&ui_style_btn_disabled, lv_color_hex(UI_COLOR_FAINT));

    lv_style_init(&ui_style_icon_btn);
    lv_style_set_bg_opa(&ui_style_icon_btn, LV_OPA_TRANSP);
    lv_style_set_border_width(&ui_style_icon_btn, 0);
    lv_style_set_shadow_width(&ui_style_icon_btn, 0);
    lv_style_set_pad_all(&ui_style_icon_btn, 0);

    lv_style_init(&ui_style_modal_backdrop);
    lv_style_set_bg_color(&ui_style_modal_backdrop, lv_color_black());
    lv_style_set_bg_opa(&ui_style_modal_backdrop, LV_OPA_50);
    lv_style_set_border_width(&ui_style_modal_backdrop, 0);
    lv_style_set_radius(&ui_style_modal_backdrop, 0);
    lv_style_set_pad_all(&ui_style_modal_backdrop, 0);
    lv_style_set_shadow_width(&ui_style_modal_backdrop, 0);

    lv_style_init(&ui_style_modal_card);
    lv_style_set_bg_color(&ui_style_modal_card, lv_color_hex(UI_COLOR_CARD));
    lv_style_set_bg_opa(&ui_style_modal_card, LV_OPA_COVER);
    lv_style_set_radius(&ui_style_modal_card, 14);
    lv_style_set_border_width(&ui_style_modal_card, 1);
    lv_style_set_border_color(&ui_style_modal_card, lv_color_hex(UI_COLOR_LINE));
    lv_style_set_pad_hor(&ui_style_modal_card, 20);
    lv_style_set_pad_ver(&ui_style_modal_card, 8);
    lv_style_set_pad_row(&ui_style_modal_card, 2);
    lv_style_set_shadow_width(&ui_style_modal_card, 0);

    lv_style_init(&ui_style_btn_spinner);
    lv_style_set_radius(&ui_style_btn_spinner, 10);
    lv_style_set_bg_color(&ui_style_btn_spinner, lv_color_hex(UI_COLOR_ROW_HI));
    lv_style_set_bg_opa(&ui_style_btn_spinner, LV_OPA_COVER);
    lv_style_set_border_width(&ui_style_btn_spinner, 1);
    lv_style_set_border_color(&ui_style_btn_spinner, lv_color_hex(UI_COLOR_OUTLINE));
    lv_style_set_text_color(&ui_style_btn_spinner, lv_color_hex(UI_COLOR_TEXT_PRIMARY));
    lv_style_set_pad_all(&ui_style_btn_spinner, 0);
    lv_style_set_shadow_width(&ui_style_btn_spinner, 0);

    lv_style_init(&ui_style_btn_spinner_pressed);
    lv_style_set_bg_color(&ui_style_btn_spinner_pressed, lv_color_hex(UI_COLOR_OUTLINE));
    lv_style_set_bg_opa(&ui_style_btn_spinner_pressed, LV_OPA_COVER);

    lv_style_init(&ui_style_switch_main);
    lv_style_set_radius(&ui_style_switch_main, LV_RADIUS_CIRCLE);
    lv_style_set_bg_color(&ui_style_switch_main, lv_color_hex(UI_COLOR_OUTLINE));
    lv_style_set_bg_opa(&ui_style_switch_main, LV_OPA_COVER);
    lv_style_set_border_width(&ui_style_switch_main, 0);

    lv_style_init(&ui_style_switch_ind);
    lv_style_set_radius(&ui_style_switch_ind, LV_RADIUS_CIRCLE);
    lv_style_set_bg_color(&ui_style_switch_ind, lv_color_hex(UI_COLOR_OK));
    lv_style_set_bg_opa(&ui_style_switch_ind, LV_OPA_COVER);

    lv_style_init(&ui_style_switch_knob);
    lv_style_set_radius(&ui_style_switch_knob, LV_RADIUS_CIRCLE);
    lv_style_set_bg_color(&ui_style_switch_knob, lv_color_hex(UI_COLOR_TEXT_PRIMARY));
    lv_style_set_bg_opa(&ui_style_switch_knob, LV_OPA_COVER);
    lv_style_set_pad_all(&ui_style_switch_knob, -3);

    lv_style_init(&ui_style_toast_catcher);
    lv_style_set_bg_opa(&ui_style_toast_catcher, LV_OPA_TRANSP);
    lv_style_set_border_width(&ui_style_toast_catcher, 0);
    lv_style_set_radius(&ui_style_toast_catcher, 0);
    lv_style_set_pad_all(&ui_style_toast_catcher, 0);
    lv_style_set_shadow_width(&ui_style_toast_catcher, 0);

    lv_style_init(&ui_style_toast_banner);
    lv_style_set_bg_color(&ui_style_toast_banner, lv_color_hex(s_state_colors[BREW_FRESH].bar));
    lv_style_set_bg_opa(&ui_style_toast_banner, LV_OPA_COVER);
    lv_style_set_border_width(&ui_style_toast_banner, 0);
    lv_style_set_radius(&ui_style_toast_banner, 0);
    lv_style_set_pad_all(&ui_style_toast_banner, 0);
    lv_style_set_shadow_width(&ui_style_toast_banner, 0);

    lv_style_init(&ui_style_wifi_toast);
    lv_style_set_bg_color(&ui_style_wifi_toast, lv_color_hex(UI_COLOR_CARD));
    lv_style_set_bg_opa(&ui_style_wifi_toast, LV_OPA_COVER);
    lv_style_set_radius(&ui_style_wifi_toast, 12);
    lv_style_set_border_width(&ui_style_wifi_toast, 1);
    lv_style_set_border_color(&ui_style_wifi_toast, lv_color_hex(UI_COLOR_OUTLINE));
    lv_style_set_pad_hor(&ui_style_wifi_toast, 16);
    lv_style_set_pad_ver(&ui_style_wifi_toast, 10);
    lv_style_set_shadow_width(&ui_style_wifi_toast, 0);

    lv_style_init(&ui_style_btn_danger);
    lv_style_set_radius(&ui_style_btn_danger, 14);
    lv_style_set_bg_color(&ui_style_btn_danger, lv_color_hex(UI_COLOR_DANGER));
    lv_style_set_bg_opa(&ui_style_btn_danger, LV_OPA_COVER);
    lv_style_set_text_color(&ui_style_btn_danger, lv_color_hex(UI_COLOR_BG));
    lv_style_set_border_width(&ui_style_btn_danger, 0);
    lv_style_set_shadow_width(&ui_style_btn_danger, 0);
}
