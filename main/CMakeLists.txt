idf_component_register(
    SRCS "main.c"
    REQUIRES board nvs_flash esp_netif esp_event esp_timer esp_app_format spi_flash app_update)

target_compile_options(${COMPONENT_LIB} PRIVATE -Wall -Wextra -Werror)
