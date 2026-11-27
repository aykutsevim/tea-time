/*
 * SPDX-FileCopyrightText: 2022 Espressif Systems (Shanghai) CO LTD
 *
 * SPDX-License-Identifier: CC0-1.0
 *
 * Board bring-up for the Waveshare ESP32-S3-Touch-LCD-4.3: RGB panel, I2C, CH422G, GT911, LVGL port.
 * Ported from docs/legacy/board_bringup/waveshare_rgb_lcd_port.c (known-good on the device).
 * Changes vs legacy: board_ names, TAG per file (B12), CH422G via shadow byte with final
 * state 0x1E = USB mode, SD deselected (B14), non-fatal touch failure, GT911 1.2 I2C config.
 */

#include "board_lcd_priv.h"
#include "board.h"
#include "board_exio.h"
#include "board_exio_priv.h"

static const char *TAG = "board";

// VSYNC event callback function
IRAM_ATTR static bool rgb_lcd_on_vsync_event(esp_lcd_panel_handle_t panel, const esp_lcd_rgb_panel_event_data_t *edata, void *user_ctx)
{
    (void)panel;
    (void)edata;
    (void)user_ctx;
    return lvgl_port_notify_rgb_vsync();
}

#if BOARD_TOUCH_GT911_ENABLED
/**
 * @brief I2C master initialization (legacy driver, research R2)
 */
static esp_err_t board_i2c_init(void)
{
    int i2c_master_port = I2C_MASTER_NUM;

    i2c_config_t i2c_conf = {
        .mode = I2C_MODE_MASTER,
        .sda_io_num = I2C_MASTER_SDA_IO,
        .scl_io_num = I2C_MASTER_SCL_IO,
        .sda_pullup_en = GPIO_PULLUP_ENABLE,
        .scl_pullup_en = GPIO_PULLUP_ENABLE,
        .master.clk_speed = I2C_MASTER_FREQ_HZ,
    };

    esp_err_t err = i2c_param_config(i2c_master_port, &i2c_conf);
    if (err != ESP_OK) {
        return err;
    }
    return i2c_driver_install(i2c_master_port, i2c_conf.mode, 0, 0, 0);
}

// GT911 INT pin (GPIO4) as output: driven low during reset to select I2C address 0x5D
static esp_err_t board_gpio_init(void)
{
    gpio_config_t io_conf = {
        .intr_type = GPIO_INTR_DISABLE,
        .pin_bit_mask = GPIO_INPUT_PIN_SEL,
        .mode = GPIO_MODE_OUTPUT,
    };
    return gpio_config(&io_conf);
}

/*
 * Touch reset through the CH422G (sequence and delays as in the legacy code).
 * Start: backlight on, panel out of reset, SD deselected, USB mode, touch held in reset (0x1C).
 * Then INT low, release touch reset -> final 0x1E (BOARD_EXIO_STATE_READY).
 */
static esp_err_t board_touch_reset(void)
{
    const uint8_t start = (1u << BOARD_EXIO_DISP) | (1u << BOARD_EXIO_LCD_RST) | (1u << BOARD_EXIO_SD_CS);
    esp_err_t err = board_exio_init(I2C_MASTER_NUM, start);
    if (err != ESP_OK) {
        return err;
    }
    esp_rom_delay_us(100 * 1000);
    gpio_set_level(GPIO_INPUT_IO_4, 0);
    esp_rom_delay_us(100 * 1000);
    err = board_exio_set(BOARD_EXIO_TP_RST, true);
    esp_rom_delay_us(200 * 1000);
    return err;
}
#endif // BOARD_TOUCH_GT911_ENABLED

// Initialize RGB LCD, CH422G, touch and LVGL port
static esp_err_t board_lcd_init(void)
{
    esp_err_t result = ESP_OK;

    ESP_LOGI(TAG, "Install RGB LCD panel driver");
    esp_lcd_panel_handle_t panel_handle = NULL;
    esp_lcd_rgb_panel_config_t panel_config = {
        .clk_src = LCD_CLK_SRC_DEFAULT,
        .timings =  {
            .pclk_hz = BOARD_LCD_PIXEL_CLOCK_HZ,
            .h_res = BOARD_LCD_H_RES,
            .v_res = BOARD_LCD_V_RES,
            .hsync_pulse_width = 4,
            .hsync_back_porch = 8,
            .hsync_front_porch = 8,
            .vsync_pulse_width = 4,
            .vsync_back_porch = 8,
            .vsync_front_porch = 8,
            .flags = {
                .pclk_active_neg = 1, // Active low pixel clock
            },
        },
        .data_width = BOARD_RGB_DATA_WIDTH,
        .bits_per_pixel = BOARD_RGB_BIT_PER_PIXEL,
        .num_fbs = LVGL_PORT_LCD_RGB_BUFFER_NUMS,
        .bounce_buffer_size_px = BOARD_RGB_BOUNCE_BUFFER_SIZE,
        .sram_trans_align = 4,
        .psram_trans_align = 64,
        .hsync_gpio_num = BOARD_LCD_IO_RGB_HSYNC,
        .vsync_gpio_num = BOARD_LCD_IO_RGB_VSYNC,
        .de_gpio_num = BOARD_LCD_IO_RGB_DE,
        .pclk_gpio_num = BOARD_LCD_IO_RGB_PCLK,
        .disp_gpio_num = BOARD_LCD_IO_RGB_DISP,
        .data_gpio_nums = {
            BOARD_LCD_IO_RGB_DATA0,
            BOARD_LCD_IO_RGB_DATA1,
            BOARD_LCD_IO_RGB_DATA2,
            BOARD_LCD_IO_RGB_DATA3,
            BOARD_LCD_IO_RGB_DATA4,
            BOARD_LCD_IO_RGB_DATA5,
            BOARD_LCD_IO_RGB_DATA6,
            BOARD_LCD_IO_RGB_DATA7,
            BOARD_LCD_IO_RGB_DATA8,
            BOARD_LCD_IO_RGB_DATA9,
            BOARD_LCD_IO_RGB_DATA10,
            BOARD_LCD_IO_RGB_DATA11,
            BOARD_LCD_IO_RGB_DATA12,
            BOARD_LCD_IO_RGB_DATA13,
            BOARD_LCD_IO_RGB_DATA14,
            BOARD_LCD_IO_RGB_DATA15,
        },
        .flags = {
            .fb_in_psram = 1,
        },
    };

    // Without the panel nothing can work: abort (contract board_init)
    ESP_ERROR_CHECK(esp_lcd_new_rgb_panel(&panel_config, &panel_handle));
    ESP_LOGI(TAG, "Initialize RGB LCD panel");
    ESP_ERROR_CHECK(esp_lcd_panel_init(panel_handle));

    esp_lcd_touch_handle_t tp_handle = NULL;
#if BOARD_TOUCH_GT911_ENABLED
    ESP_LOGI(TAG, "Initialize I2C bus");
    esp_err_t tp_err = board_i2c_init();
    if (tp_err == ESP_OK) {
        ESP_LOGI(TAG, "Initialize GPIO");
        tp_err = board_gpio_init();
    }
    if (tp_err == ESP_OK) {
        ESP_LOGI(TAG, "Initialize Touch LCD");
        tp_err = board_touch_reset();
    }

    esp_lcd_panel_io_handle_t tp_io_handle = NULL;
    esp_lcd_panel_io_i2c_config_t tp_io_config = ESP_LCD_TOUCH_IO_I2C_GT911_CONFIG();
    // GT911 driver >= 1.2 sets scl_speed_hz, which the legacy I2C bus path rejects (bus speed comes from i2c_param_config)
    tp_io_config.scl_speed_hz = 0;

    if (tp_err == ESP_OK) {
        ESP_LOGI(TAG, "Initialize I2C panel IO");
        tp_err = esp_lcd_new_panel_io_i2c((esp_lcd_i2c_bus_handle_t)I2C_MASTER_NUM, &tp_io_config, &tp_io_handle);
    }

    const esp_lcd_touch_config_t tp_cfg = {
        .x_max = BOARD_LCD_H_RES,
        .y_max = BOARD_LCD_V_RES,
        .rst_gpio_num = BOARD_PIN_NUM_TOUCH_RST,
        .int_gpio_num = BOARD_PIN_NUM_TOUCH_INT,
        .levels = {
            .reset = 0,
            .interrupt = 0,
        },
        .flags = {
            .swap_xy = 0,
            .mirror_x = 0,
            .mirror_y = 0,
        },
    };
    if (tp_err == ESP_OK) {
        ESP_LOGI(TAG, "Initialize touch controller GT911");
        tp_err = esp_lcd_touch_new_i2c_gt911(tp_io_handle, &tp_cfg, &tp_handle);
    }
    if (tp_err != ESP_OK) {
        // Touch failure is not fatal: the display still comes up without an input device (spec edge case)
        ESP_LOGE(TAG, "touch init failed: %s - continuing without touch", esp_err_to_name(tp_err));
        tp_handle = NULL;
    }

    ESP_LOGI(TAG, "EXIO state 0x%02X", board_exio_state());
    if (board_exio_state() != BOARD_EXIO_STATE_READY) {
        ESP_LOGE(TAG, "EXIO state is not 0x%02X", BOARD_EXIO_STATE_READY);
        result = ESP_ERR_INVALID_STATE;
    }
#endif // BOARD_TOUCH_GT911_ENABLED

    // LVGL task, tick and display/indev drivers; without them there is no UI
    ESP_ERROR_CHECK(lvgl_port_init(panel_handle, tp_handle));

    esp_lcd_rgb_panel_event_callbacks_t cbs = {
#if BOARD_RGB_BOUNCE_BUFFER_SIZE > 0
        .on_bounce_frame_finish = rgb_lcd_on_vsync_event,
#else
        .on_vsync = rgb_lcd_on_vsync_event,
#endif
    };
    ESP_ERROR_CHECK(esp_lcd_rgb_panel_register_event_callbacks(panel_handle, &cbs, NULL));

    return result;
}

/******************************* Public board API (board.h) **************************************/
esp_err_t board_init(void)
{
    return board_lcd_init();
}

bool board_lvgl_lock(int timeout_ms)
{
    return lvgl_port_lock(timeout_ms);
}

void board_lvgl_unlock(void)
{
    lvgl_port_unlock();
}

esp_err_t board_backlight_set(bool on)
{
    return board_exio_set(BOARD_EXIO_DISP, on);
}
