idf_component_register(
    SRCS "brew_timer.c"
    INCLUDE_DIRS "include"
    PRIV_REQUIRES esp_timer)

target_compile_options(${COMPONENT_LIB} PRIVATE -Wall -Wextra -Werror)
