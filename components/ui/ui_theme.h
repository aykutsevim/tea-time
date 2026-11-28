/*
 * Colour tokens and shared styles — Design B · Gece Ocağı (docs/design/ui-spec.md §3, decisions D4).
 */
#pragma once

#include "lvgl.h"
#include "brew_model.h"

/* Neutral palette (ui-spec §3.2) */
#define UI_COLOR_BG             0x15110E
#define UI_COLOR_CARD           0x211B17
#define UI_COLOR_TEXT_PRIMARY   0xF3ECE4
#define UI_COLOR_TEXT_SECONDARY 0xC9BDB1
#define UI_COLOR_TEXT_DONE      0xE6DCD2
#define UI_COLOR_MUTED          0xA89C90
#define UI_COLOR_FAINT          0x6E635A
#define UI_COLOR_LINE           0x2E2621
#define UI_COLOR_OUTLINE        0x4A3F37
#define UI_COLOR_ROW_HI         0x2A221D
#define UI_COLOR_OK             0x7FC79A
#define UI_COLOR_WARN           0xF2B866
#define UI_COLOR_DANGER         0xF0646B

/* Per-state colours (ui-spec §3.1) */
typedef struct {
    uint32_t bar;      /* arc fill, start button, marker, list dot */
    uint32_t dim;      /* arc track */
    uint32_t text;     /* chip, title, current list name */
    uint32_t halo;     /* image circle */
    uint32_t btn_text; /* start button text */
} ui_state_colors_t;

const ui_state_colors_t *ui_theme_state(brew_state_t s);

/* Chip colour: state `text`, SPOILED `danger` (D10). */
lv_color_t ui_theme_chip_color(brew_state_t s);

/* Shared styles, valid after ui_theme_init(). */
extern lv_style_t ui_style_screen;
extern lv_style_t ui_style_plain;        /* transparent container */
extern lv_style_t ui_style_btn_primary;  /* start pill; bg/text set per state */
extern lv_style_t ui_style_btn_outline;  /* Sıfırla pill */
extern lv_style_t ui_style_btn_disabled; /* LV_STATE_DISABLED look for both */
extern lv_style_t ui_style_icon_btn;
extern lv_style_t ui_style_modal_backdrop;
extern lv_style_t ui_style_modal_card;
extern lv_style_t ui_style_btn_spinner;
extern lv_style_t ui_style_btn_spinner_pressed;
extern lv_style_t ui_style_switch_main;
extern lv_style_t ui_style_switch_ind;
extern lv_style_t ui_style_switch_knob;
extern lv_style_t ui_style_toast_catcher;
extern lv_style_t ui_style_toast_banner;
extern lv_style_t ui_style_wifi_toast;
extern lv_style_t ui_style_btn_danger;

void ui_theme_init(void);
