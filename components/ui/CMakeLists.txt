idf_component_register(
    SRCS
        "ui_main.c"
        "ui_alerts.c"
        "ui_settings_overlay.c"
        "ui_wifi.c"
        "ui_strings.c"
        "ui_theme.c"
        "fonts/font_dmsans_12b.c"
        "fonts/font_dmsans_14.c"
        "fonts/font_dmsans_14b.c"
        "fonts/font_dmsans_15.c"
        "fonts/font_dmsans_17sb.c"
        "fonts/font_dmsans_31b.c"
        "fonts/font_dmmono_14.c"
        "fonts/font_dmmono_16.c"
        "fonts/font_dmmono_40.c"
        "fonts/font_dmmono_46.c"
        "fonts/font_icons_20.c"
        "images/img_tea_idle.c"
        "images/img_tea_brewing.c"
        "images/img_tea_ready.c"
        "images/img_tea_spoiled.c"
    INCLUDE_DIRS "include"
    PRIV_INCLUDE_DIRS "."
    REQUIRES board brew_model brew_timer settings net
    PRIV_REQUIRES esp_event esp_timer)

target_compile_options(${COMPONENT_LIB} PRIVATE -Wall -Wextra -Werror)
