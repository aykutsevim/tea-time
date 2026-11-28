idf_component_register(
    SRCS "wifi_mgr.c" "captive_dns.c" "time_sync.c"
    INCLUDE_DIRS "include"
    REQUIRES esp_event esp_netif esp_wifi settings
    PRIV_REQUIRES esp_hw_support esp_timer lwip mbedtls)

target_compile_options(${COMPONENT_LIB} PRIVATE -Wall -Wextra -Werror)
