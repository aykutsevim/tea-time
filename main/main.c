/*
 * Tea Timer — application entry point.
 * Slice 01: board bring-up with a placeholder screen and developer diagnostics.
 */
#include <inttypes.h>

#include "esp_app_desc.h"
#include "esp_err.h"
#include "esp_event.h"
#include "esp_flash.h"
#include "esp_log.h"
#include "esp_netif.h"
#include "esp_ota_ops.h"
#include "esp_partition.h"
#include "esp_timer.h"
#include "nvs_flash.h"
#include "lvgl.h"

#include "board.h"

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

/* DIAG: remove in slice 03 — touch coordinate readout (FR-003, FR-004). Runs in the LVGL task. */
static lv_obj_t *s_touch_label;

static void touch_event_cb(lv_event_t *e)
{
    static lv_point_t last = { .x = -1, .y = -1 };
    lv_indev_t *indev = lv_indev_get_act();
    if (indev == NULL) {
        return;
    }
    lv_point_t p;
    lv_indev_get_point(indev, &p);

    if (lv_event_get_code(e) == LV_EVENT_RELEASED) {
        lv_label_set_text_fmt(s_touch_label, "x=%d y=%d (released)", (int)p.x, (int)p.y);
        last = p;
        return;
    }
    if (p.x != last.x || p.y != last.y) {
        lv_label_set_text_fmt(s_touch_label, "x=%d y=%d", (int)p.x, (int)p.y);
        last = p;
    }
}

/* DIAG: remove in slice 03 — backlight test (FR-005, research R8). Runs in the LVGL task. */
static void backlight_restore_cb(lv_timer_t *t)
{
    board_backlight_set(true);
    lv_timer_del(t);
}

static void backlight_test_cb(lv_event_t *e)
{
    (void)e;
    if (board_backlight_set(false) == ESP_OK) {
        lv_timer_t *t = lv_timer_create(backlight_restore_cb, 3000, NULL);
        lv_timer_set_repeat_count(t, 1);
    }
}

/* Logs the first completed draw of the screen (FR-001, FR-014). Runs in the LVGL task.
 * lv_refr_now() must not be called from app_main: the port's flush waits for a vsync
 * notification addressed to the LVGL task, so a refresh from another task would block. */
static void first_frame_cb(lv_event_t *e)
{
    ESP_LOGI(TAG, "first frame at %" PRId64 " ms", esp_timer_get_time() / 1000);
    lv_obj_remove_event_cb(lv_event_get_current_target(e), first_frame_cb);
}

/* Placeholder screen. Must be called with the LVGL lock held. */
static void create_placeholder_screen(void)
{
    lv_obj_t *scr = lv_scr_act();
    lv_obj_set_style_bg_color(scr, lv_color_hex(0xF5F3EF), 0);
    lv_obj_set_style_bg_opa(scr, LV_OPA_COVER, 0);

    lv_obj_t *title = lv_label_create(scr);
    lv_label_set_text(title, "Tea Timer");
    lv_obj_set_style_text_font(title, &lv_font_montserrat_24, 0);
    lv_obj_set_style_text_color(title, lv_color_hex(0x1F1A17), 0);
    lv_obj_align(title, LV_ALIGN_TOP_MID, 0, 120);

    lv_obj_t *version = lv_label_create(scr);
    lv_label_set_text_fmt(version, "v%s", esp_app_get_description()->version);
    lv_obj_set_style_text_font(version, &lv_font_montserrat_16, 0);
    lv_obj_set_style_text_color(version, lv_color_hex(0x6F675F), 0);
    lv_obj_align_to(version, title, LV_ALIGN_OUT_BOTTOM_MID, 0, 12);

    /* DIAG: remove in slice 03 */
    s_touch_label = lv_label_create(scr);
    lv_label_set_text(s_touch_label, "touch: -");
    lv_obj_set_style_text_font(s_touch_label, &lv_font_montserrat_20, 0);
    lv_obj_set_style_text_color(s_touch_label, lv_color_hex(0x4A423B), 0);
    lv_obj_align(s_touch_label, LV_ALIGN_BOTTOM_LEFT, 24, -24);
    lv_obj_add_flag(scr, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_add_event_cb(scr, touch_event_cb, LV_EVENT_PRESSING, NULL);
    lv_obj_add_event_cb(scr, touch_event_cb, LV_EVENT_RELEASED, NULL);

    /* DIAG: remove in slice 03 */
    lv_obj_t *btn = lv_btn_create(scr);
    lv_obj_set_size(btn, 220, 56);
    lv_obj_align(btn, LV_ALIGN_BOTTOM_RIGHT, -24, -24);
    lv_obj_add_event_cb(btn, backlight_test_cb, LV_EVENT_CLICKED, NULL);
    lv_obj_t *btn_label = lv_label_create(btn);
    lv_label_set_text(btn_label, "Backlight test");
    lv_obj_set_style_text_font(btn_label, &lv_font_montserrat_20, 0);
    lv_obj_center(btn_label);

    lv_obj_add_event_cb(scr, first_frame_cb, LV_EVENT_DRAW_POST_END, NULL);
}

void app_main(void)
{
    log_flash_layout();
    nvs_init();
    ESP_ERROR_CHECK(esp_event_loop_create_default());
    ESP_ERROR_CHECK(esp_netif_init());

    esp_err_t err = board_init();
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "board_init: %s", esp_err_to_name(err));
    }
    ESP_LOGI(TAG, "board_init done at %" PRId64 " ms", esp_timer_get_time() / 1000);

    if (board_lvgl_lock(-1)) {
        create_placeholder_screen();
        board_lvgl_unlock();
    }
}
