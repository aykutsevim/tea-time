#ifndef BOARD_LCD_PRIV_H
#define BOARD_LCD_PRIV_H

#include "esp_log.h"
#include "esp_heap_caps.h"
#include "driver/gpio.h"
#include "driver/i2c.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_lcd_panel_ops.h"
#include "esp_lcd_panel_rgb.h"
#include "esp_lcd_touch_gt911.h"
#include "lvgl_port.h"
#include "board.h"   /* BOARD_LCD_H_RES, BOARD_LCD_V_RES */

#define BOARD_TOUCH_GT911_ENABLED 1 // 1 initiates the touch, 0 closes the touch.

#define I2C_MASTER_SCL_IO           9       /*!< GPIO number used for I2C master clock */
#define I2C_MASTER_SDA_IO           8       /*!< GPIO number used for I2C master data  */
#define I2C_MASTER_NUM              0       /*!< I2C master i2c port number, the number of i2c peripheral interfaces available will depend on the chip */
#define I2C_MASTER_FREQ_HZ          400000                     /*!< I2C master clock frequency */
#define I2C_MASTER_TX_BUF_DISABLE   0                          /*!< I2C master doesn't need buffer */
#define I2C_MASTER_RX_BUF_DISABLE   0                          /*!< I2C master doesn't need buffer */
#define I2C_MASTER_TIMEOUT_MS       1000

#define GPIO_INPUT_IO_4    4
#define GPIO_INPUT_PIN_SEL  1ULL<<GPIO_INPUT_IO_4
////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
//////////////////// Please update the following configuration according to your LCD spec //////////////////////////////
////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
#define BOARD_LCD_PIXEL_CLOCK_HZ      (16 * 1000 * 1000)
#define BOARD_LCD_BIT_PER_PIXEL       (16)
#define BOARD_RGB_BIT_PER_PIXEL       (16)
#define BOARD_RGB_DATA_WIDTH          (16)
#define BOARD_RGB_BOUNCE_BUFFER_SIZE  (BOARD_LCD_H_RES * CONFIG_BOARD_LCD_RGB_BOUNCE_BUFFER_HEIGHT)
#define BOARD_LCD_IO_RGB_DISP         (-1)             // -1 if not used
#define BOARD_LCD_IO_RGB_VSYNC        (GPIO_NUM_3)
#define BOARD_LCD_IO_RGB_HSYNC        (GPIO_NUM_46)
#define BOARD_LCD_IO_RGB_DE           (GPIO_NUM_5)
#define BOARD_LCD_IO_RGB_PCLK         (GPIO_NUM_7)
#define BOARD_LCD_IO_RGB_DATA0        (GPIO_NUM_14)
#define BOARD_LCD_IO_RGB_DATA1        (GPIO_NUM_38)
#define BOARD_LCD_IO_RGB_DATA2        (GPIO_NUM_18)
#define BOARD_LCD_IO_RGB_DATA3        (GPIO_NUM_17)
#define BOARD_LCD_IO_RGB_DATA4        (GPIO_NUM_10)
#define BOARD_LCD_IO_RGB_DATA5        (GPIO_NUM_39)
#define BOARD_LCD_IO_RGB_DATA6        (GPIO_NUM_0)
#define BOARD_LCD_IO_RGB_DATA7        (GPIO_NUM_45)
#define BOARD_LCD_IO_RGB_DATA8        (GPIO_NUM_48)
#define BOARD_LCD_IO_RGB_DATA9        (GPIO_NUM_47)
#define BOARD_LCD_IO_RGB_DATA10       (GPIO_NUM_21)
#define BOARD_LCD_IO_RGB_DATA11       (GPIO_NUM_1)
#define BOARD_LCD_IO_RGB_DATA12       (GPIO_NUM_2)
#define BOARD_LCD_IO_RGB_DATA13       (GPIO_NUM_42)
#define BOARD_LCD_IO_RGB_DATA14       (GPIO_NUM_41)
#define BOARD_LCD_IO_RGB_DATA15       (GPIO_NUM_40)

#define BOARD_LCD_IO_RST              (-1)             // -1 if not used
#define BOARD_PIN_NUM_BK_LIGHT        (-1)    // -1 if not used
#define BOARD_LCD_BK_LIGHT_ON_LEVEL   (1)
#define BOARD_LCD_BK_LIGHT_OFF_LEVEL  !BOARD_LCD_BK_LIGHT_ON_LEVEL

#define BOARD_PIN_NUM_TOUCH_RST       (-1)            // -1 if not used
#define BOARD_PIN_NUM_TOUCH_INT       (-1)            // -1 if not used






#endif