idf_component_register(
    SRCS "main.c"
    REQUIRES board brew_timer settings ui net web nvs_flash esp_netif esp_event esp_timer spi_flash app_update)

target_compile_options(${COMPONENT_LIB} PRIVATE -Wall -Wextra -Werror)
