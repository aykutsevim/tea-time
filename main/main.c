/*
 * Tea Timer — application entry point.
 * Init order (docs/design/technical-spec.md §5): NVS -> event loop -> netif -> settings -> board -> UI.
 */
#include <inttypes.h>

#include "esp_err.h"
#include "esp_event.h"
#include "esp_flash.h"
#include "esp_log.h"
#include "esp_netif.h"
#include "esp_ota_ops.h"
#include "esp_partition.h"
#include "esp_timer.h"
#include "nvs_flash.h"

#include "board.h"
#include "brew_timer.h"
#include "buzzer.h"
#include "settings.h"
#include "time_sync.h"
#include "ui.h"
#include "web_server.h"
#include "wifi_mgr.h"

static const char *TAG = "main";

static void nvs_init(void)
{
    esp_err_t err = nvs_flash_init();
    if (err == ESP_ERR_NVS_NO_FREE_PAGES || err == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        ESP_LOGW(TAG, "NVS partition needs erase (%s)", esp_err_to_name(err));
        ESP_ERROR_CHECK(nvs_flash_erase());
        err = nvs_flash_init();
    }
    ESP_ERROR_CHECK(err);
}

/* The bootloader runs at WARN level (boot time), so the app reports flash and partitions itself. */
static void log_flash_layout(void)
{
    uint32_t flash_size = 0;
    if (esp_flash_get_size(NULL, &flash_size) == ESP_OK) {
        ESP_LOGI(TAG, "flash size: %" PRIu32 " MB", flash_size / (1024 * 1024));
    }

    esp_partition_iterator_t it = esp_partition_find(ESP_PARTITION_TYPE_ANY, ESP_PARTITION_SUBTYPE_ANY, NULL);
    for (; it != NULL; it = esp_partition_next(it)) {
        const esp_partition_t *p = esp_partition_get(it);
        ESP_LOGI(TAG, "partition %-8s type %d sub 0x%02x offset 0x%06" PRIx32 " size 0x%06" PRIx32,
                 p->label, (int)p->type, (unsigned)p->subtype, p->address, p->size);
    }
    esp_partition_iterator_release(it);

    const esp_partition_t *running = esp_ota_get_running_partition();
    if (running != NULL) {
        ESP_LOGI(TAG, "running partition: %s", running->label);
    }
}

void app_main(void)
{
    log_flash_layout();
    nvs_init();
    ESP_ERROR_CHECK(esp_event_loop_create_default());
    ESP_ERROR_CHECK(esp_netif_init());
    ESP_ERROR_CHECK(settings_load());
    ESP_ERROR_CHECK(time_sync_start());
    brew_timer_init();

    esp_err_t err = board_init();
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "board_init: %s", esp_err_to_name(err));
    }
    ESP_LOGI(TAG, "board_init done at %" PRId64 " ms", esp_timer_get_time() / 1000);
    ESP_ERROR_CHECK(buzzer_init());

    if (board_lvgl_lock(-1)) {
        ui_main_create();
        board_lvgl_unlock();
    }

    ESP_ERROR_CHECK(wifi_mgr_start());
    ESP_ERROR_CHECK(web_server_start());
}
