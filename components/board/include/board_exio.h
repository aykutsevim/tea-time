/*
 * CH422G IO-expander outputs (EXIO0..7) of the Waveshare ESP32-S3-Touch-LCD-4.3.
 * Bits per docs/hardware/hardware.md §3; contract: specs/002-board-bringup/contracts/board-api.md.
 */
#pragma once

#include <stdbool.h>
#include <stdint.h>
#include "esp_err.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    BOARD_EXIO_TP_RST  = 1, /* GT911 reset, active low */
    BOARD_EXIO_DISP    = 2, /* backlight enable, 1 = on */
    BOARD_EXIO_LCD_RST = 3, /* panel reset, active low */
    BOARD_EXIO_SD_CS   = 4, /* TF card chip select, active low */
    BOARD_EXIO_USB_SEL = 5, /* 0 = native USB on GPIO19/20, 1 = CAN */
} board_exio_bit_t;

/* Expected state after board_init(): TP_RST, DISP, LCD_RST, SD_CS high; USB_SEL low (USB mode). */
#define BOARD_EXIO_STATE_READY 0x1E

/* Read-modify-write one bit of the shadow byte and write the whole byte to the CH422G. Mutex-protected. */
esp_err_t board_exio_set(board_exio_bit_t bit, bool level);

/* Current shadow value of one bit. */
bool board_exio_get(board_exio_bit_t bit);

/* Whole shadow byte (diagnostics/logging). */
uint8_t board_exio_state(void);

#ifdef __cplusplus
}
#endif
