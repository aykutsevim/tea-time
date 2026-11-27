/*
 * Board support for the Waveshare ESP32-S3-Touch-LCD-4.3.
 * Public API — see specs/002-board-bringup/contracts/board-api.md.
 */
#pragma once

#include <stdbool.h>
#include "esp_err.h"

#ifdef __cplusplus
extern "C" {
#endif

#define BOARD_LCD_H_RES 800
#define BOARD_LCD_V_RES 480

/* Brings up I2C, CH422G, RGB panel, GT911 touch and the LVGL port. Call once from app_main.
 * ESP_OK: all up, EXIO state 0x1E. ESP_ERR_INVALID_STATE: display works but the EXIO end state
 * is wrong (logged). A touch failure is logged and not returned. A panel failure aborts. */
esp_err_t board_init(void);

/* LVGL mutex (recursive). timeout_ms = -1 waits forever. Returns true if taken. */
bool board_lvgl_lock(int timeout_ms);
void board_lvgl_unlock(void);

/* Backlight on/off through CH422G EXIO2 (no dimming on this board). Safe from any task. */
esp_err_t board_backlight_set(bool on);

#ifdef __cplusplus
}
#endif
