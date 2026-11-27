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

/* Brings up I2C, CH422G, RGB panel, GT911 touch and the LVGL port. Call once from app_main. */
esp_err_t board_init(void);

/* LVGL mutex (recursive). timeout_ms = -1 waits forever. Returns true if taken. */
bool board_lvgl_lock(int timeout_ms);
void board_lvgl_unlock(void);

#ifdef __cplusplus
}
#endif
