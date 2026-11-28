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

/* Settings overlay (slice 04, contracts/settings-api.md §3) */
#define UI_SETTINGS_ROWS 4
extern const char *const UI_STR_SETTINGS_TITLE;
extern const char *const ui_str_settings_row[UI_SETTINGS_ROWS];
extern const char *const UI_STR_SETTINGS_MIN_FMT; /* one "%u" for minutes */
extern const char *const UI_STR_SETTINGS_MINUS;
extern const char *const UI_STR_SETTINGS_PLUS;
extern const char *const UI_STR_SETTINGS_SOUND;
extern const char *const UI_STR_SETTINGS_BTN_DEFAULT;
extern const char *const UI_STR_SETTINGS_BTN_CANCEL;
extern const char *const UI_STR_SETTINGS_BTN_SAVE;
extern const char *const UI_STR_SETTINGS_ERR_ORDER;
extern const char *const UI_STR_SETTINGS_ERR_RANGE;
extern const char *const UI_STR_SETTINGS_ERR_WHOLE;

/* Sound alerts (slice 05, contracts/alerts-api.md §6) */
extern const char *const UI_STR_TOAST_READY;
extern const char *const UI_STR_SETTINGS_BTN_TEST;

/* Wi-Fi provisioning & status (slice 06, contracts/net-web-api.md §6) */
extern const char *const UI_STR_WIFI_AP_BADGE;
extern const char *const UI_STR_WIFI_BANNER_TITLE;
extern const char *const UI_STR_WIFI_BANNER_MSG_FMT;      /* one "%s" for AP SSID */
extern const char *const UI_STR_WIFI_BANNER_PASS_FMT;     /* one "%s" for AP password */
extern const char *const UI_STR_WIFI_BANNER_CLOSE;
extern const char *const UI_STR_WIFI_TOAST_CONNECTED_FMT; /* "%s" SSID, "%s" IP */
extern const char *const UI_STR_WIFI_TOAST_CONNECTING_FMT; /* "%s" SSID */
extern const char *const UI_STR_WIFI_FORGET_TITLE;
extern const char *const UI_STR_WIFI_FORGET_BODY;
extern const char *const UI_STR_WIFI_FORGET_CANCEL;
extern const char *const UI_STR_WIFI_FORGET_CONFIRM;

/* Turkish calendar & clock formatting (slice 07, contracts/time-resume-api.md §5) */
extern const char *const ui_str_weekday[7];
extern const char *const ui_str_month[12];
extern const char *const UI_STR_DATE_FMT;      /* "%d %s %d": day, month, year */
extern const char *const UI_STR_CLOCK_HM_FMT;  /* "%02d:%02d" */
extern const char *const UI_STR_CLOCK_SEC_FMT; /* ":%02d" */
