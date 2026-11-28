idf_component_register(
    SRCS "brew_timer.c"
    INCLUDE_DIRS "include"
    REQUIRES brew_model settings net
    PRIV_REQUIRES esp_timer esp_event)

target_compile_options(${COMPONENT_LIB} PRIVATE -Wall -Wextra -Werror)
