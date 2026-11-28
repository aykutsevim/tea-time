idf_component_register(
    SRCS "main.c"
    REQUIRES board settings ui nvs_flash esp_netif esp_event esp_timer spi_flash app_update)

target_compile_options(${COMPONENT_LIB} PRIVATE -Wall -Wextra -Werror)
