idf_component_register(
    SRCS "settings.c"
    INCLUDE_DIRS "include"
    REQUIRES brew_model esp_event
    PRIV_REQUIRES nvs_flash)

target_compile_options(${COMPONENT_LIB} PRIVATE -Wall -Wextra -Werror)
