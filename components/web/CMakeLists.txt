idf_component_register(
    SRCS "web_server.c"
    INCLUDE_DIRS "include"
    EMBED_TXTFILES "www/provision.html"
    REQUIRES esp_http_server net
    PRIV_REQUIRES json brew_model brew_timer settings esp_app_format)

target_compile_options(${COMPONENT_LIB} PRIVATE -Wall -Wextra -Werror)
