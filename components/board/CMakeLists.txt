idf_component_register(
    SRCS "board_lcd.c" "board_exio.c" "lvgl_port.c" "buzzer.c"
    INCLUDE_DIRS "include"
    PRIV_INCLUDE_DIRS "."
    REQUIRES esp_lcd
    PRIV_REQUIRES driver esp_timer)

target_compile_options(${COMPONENT_LIB} PRIVATE -Wall -Wextra -Werror)
