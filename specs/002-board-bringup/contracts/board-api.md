# Contract: `components/board` public API

Headers in `components/board/include/`. Everything else in the component is private. Later slices (UI, buzzer, Wi-Fi) depend only on this surface.

## `board.h`

```c
#include "esp_err.h"
#include <stdbool.h>

/* Brings up I2C, CH422G, RGB panel, GT911 touch and the LVGL port (task + tick + display/indev drivers).
 * Call once from app_main after nvs/event loop init.
 * Returns:
 *   ESP_OK                 everything up, EXIO state 0x1E
 *   ESP_ERR_INVALID_STATE  init finished and the display works, but the EXIO end state is not 0x1E (logged)
 * A touch-controller failure is logged and does NOT fail the call (display still comes up, no input device).
 * An RGB panel creation failure aborts (ESP_ERROR_CHECK): nothing can work without the display. */
esp_err_t board_init(void);

/* LVGL mutex. Every lv_* call from a task other than the LVGL task MUST be wrapped.
 * timeout_ms: -1 = wait forever. Returns true if taken. Recursive. */
bool board_lvgl_lock(int timeout_ms);
void board_lvgl_unlock(void);

/* Backlight on/off through CH422G EXIO2. On/off only (no dimming on this board).
 * Safe from any task, including the LVGL task. */
esp_err_t board_backlight_set(bool on);

/* Display geometry for UI code. */
#define BOARD_LCD_H_RES 800
#define BOARD_LCD_V_RES 480
```

## `board_exio.h`

```c
typedef enum {
    BOARD_EXIO_TP_RST  = 1,
    BOARD_EXIO_DISP    = 2,
    BOARD_EXIO_LCD_RST = 3,
    BOARD_EXIO_SD_CS   = 4,
    BOARD_EXIO_USB_SEL = 5,
} board_exio_bit_t;

/* Read-modify-write one bit of the CH422G shadow byte and write it out. Mutex-protected. */
esp_err_t board_exio_set(board_exio_bit_t bit, bool level);
/* Current shadow value of one bit. */
bool board_exio_get(board_exio_bit_t bit);
/* Whole shadow byte (diagnostics/logging). */
uint8_t board_exio_state(void);
```

## Behavioural guarantees

| # | Guarantee | Checked by |
|---|---|---|
| G1 | After `board_init()` returns ESP_OK: backlight on, panel and touch out of reset, SD deselected, USB mode — `board_exio_state() == 0x1E` | log line + quickstart §3 |
| G2 | `board_init()` returns < 1 s after app start, so the first frame fits the 2 s budget | `board_init done at N ms` log line, quickstart §2 |
| G3 | LVGL handlers run in the LVGL task (core 1); callers outside must use the lock | constitution III |
| G4 | No API blocks longer than one I2C transaction (≤ 1 s timeout) | code review |
| G5 | No symbol from LVGL demos is linked | quickstart §5 |

## Deferred (not in this slice)

`board_rtc_*` (decisions Q13), `buzzer_*` (slice 05, same component).
