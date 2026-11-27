# brew_model: pure C11 brew state logic (constitution II).
# The same sources build inside ESP-IDF (firmware) and as a plain host library (unit tests).
if(ESP_PLATFORM)
    idf_component_register(
        SRCS "brew_model.c"
        INCLUDE_DIRS "include")
    target_compile_options(${COMPONENT_LIB} PRIVATE -Wall -Wextra -Werror)
else()
    add_library(brew_model STATIC brew_model.c)
    target_include_directories(brew_model PUBLIC include)
    target_compile_features(brew_model PUBLIC c_std_11)
    target_compile_options(brew_model PRIVATE -Wall -Wextra -Werror -pedantic)
endif()
