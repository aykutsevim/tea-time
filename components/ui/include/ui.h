/*
 * Tea Timer main screen. Contract: specs/004-main-screen/contracts/ui-api.md.
 */
#pragma once

#ifdef __cplusplus
extern "C" {
#endif

/* Build the main screen and start the refresh timer.
 * Call once from app_main with board_lvgl_lock() held. */
void ui_main_create(void);

#ifdef __cplusplus
}
#endif
