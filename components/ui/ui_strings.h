/*
 * All user-visible texts of the UI (functional-spec FR-2, constitution VI).
 * Values in ui_strings.c; keys per specs/004-main-screen/contracts/ui-api.md.
 */
#pragma once

#include "brew_model.h"

#define UI_FOOTER_STAGES 5

/* Per state, indexed by brew_state_t (BREW_IDLE .. BREW_SPOILED). */
extern const char *const ui_str_chip[BREW_STATE_COUNT];
extern const char *const ui_str_title[BREW_STATE_COUNT];
extern const char *const ui_str_desc[BREW_STATE_COUNT];

/* Next line, indexed by brew_state_t; only BREWING..OVER are used. One "%u" for minutes. */
extern const char *const ui_str_next_fmt[BREW_STATE_COUNT];
extern const char *const ui_str_next_under_minute[BREW_STATE_COUNT];
extern const char *const UI_STR_NEXT_SPOILED;
extern const char *const UI_STR_IDLE_HINT;

extern const char *const UI_STR_BTN_START;
extern const char *const UI_STR_BTN_RESET;
extern const char *const UI_STR_ELAPSED_SUFFIX;

extern const char *const UI_STR_CLOCK_UNSYNCED;
extern const char *const UI_STR_WEEKDAY_UNSYNCED;
extern const char *const UI_STR_DATE_UNSYNCED;

/* Stage list */
extern const char *const ui_str_stage[UI_FOOTER_STAGES];
extern const char *const UI_STR_NOW;
extern const char *const UI_STR_OFFSET_FMT; /* one "%u" for minutes */
extern const char *const UI_STR_NO_TIME;

/* Debug: CONFIG_TEA_UI_GLYPH_TEST */
extern const char *const UI_STR_GLYPH_TEST;
