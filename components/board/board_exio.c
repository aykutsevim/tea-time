/*
 * CH422G output control through a shadow byte (replaces the legacy magic bytes, bug B14).
 *
 * The CH422G is addressed by command byte rather than a device address
 * (datasheet docs/hardware/datasheets/CH422DS1_EN.pdf):
 *   0x24 (7-bit) = Set System Parameter; 0x01 makes IO0..IO7 push-pull outputs
 *   0x38 (7-bit) = Write IO7..IO0 output levels
 */
#include "board_exio.h"
#include "board_exio_priv.h"

#include "driver/i2c.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"

static const char *TAG = "board_exio";

#define CH422G_ADDR_SYSTEM 0x24
#define CH422G_ADDR_OUTPUT 0x38
#define CH422G_SYS_IO_OE   0x01
#define CH422G_TIMEOUT_MS  1000

static int s_i2c_port = -1;
static uint8_t s_shadow;
static SemaphoreHandle_t s_lock;

static esp_err_t write_shadow_locked(void)
{
    return i2c_master_write_to_device(s_i2c_port, CH422G_ADDR_OUTPUT, &s_shadow, 1,
                                      pdMS_TO_TICKS(CH422G_TIMEOUT_MS));
}

esp_err_t board_exio_init(int i2c_port, uint8_t initial_state)
{
    if (s_lock == NULL) {
        s_lock = xSemaphoreCreateMutex();
        if (s_lock == NULL) {
            return ESP_ERR_NO_MEM;
        }
    }
    s_i2c_port = i2c_port;

    uint8_t sys = CH422G_SYS_IO_OE;
    esp_err_t err = i2c_master_write_to_device(s_i2c_port, CH422G_ADDR_SYSTEM, &sys, 1,
                                               pdMS_TO_TICKS(CH422G_TIMEOUT_MS));
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "CH422G output mode failed: %s", esp_err_to_name(err));
        return err;
    }

    xSemaphoreTake(s_lock, portMAX_DELAY);
    s_shadow = initial_state;
    err = write_shadow_locked();
    xSemaphoreGive(s_lock);
    return err;
}

esp_err_t board_exio_set(board_exio_bit_t bit, bool level)
{
    if (s_lock == NULL) {
        return ESP_ERR_INVALID_STATE;
    }
    xSemaphoreTake(s_lock, portMAX_DELAY);
    uint8_t mask = (uint8_t)(1u << bit);
    s_shadow = level ? (uint8_t)(s_shadow | mask) : (uint8_t)(s_shadow & ~mask);
    esp_err_t err = write_shadow_locked();
    xSemaphoreGive(s_lock);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "write EXIO%d=%d failed: %s", (int)bit, (int)level, esp_err_to_name(err));
    }
    return err;
}

bool board_exio_get(board_exio_bit_t bit)
{
    return (s_shadow >> bit) & 1u;
}

uint8_t board_exio_state(void)
{
    return s_shadow;
}
