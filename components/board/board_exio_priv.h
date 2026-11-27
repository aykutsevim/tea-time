/* Component-private CH422G setup, called once by board_lcd.c during board_init(). */
#pragma once

#include <stdint.h>
#include "esp_err.h"

/* Puts the CH422G into output mode and writes initial_state. The I2C driver must already be installed. */
esp_err_t board_exio_init(int i2c_port, uint8_t initial_state);
