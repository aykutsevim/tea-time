# Host unit tests for components/brew_model (no device needed).
# Usage (repo root):
#   cmake -S components/brew_model/test -B build-host -G Ninja
#   cmake --build build-host
#   ctest --test-dir build-host --output-on-failure
cmake_minimum_required(VERSION 3.16)
project(brew_model_host_tests C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

add_subdirectory(.. brew_model_build)

add_executable(test_brew_model
    test_main.c
    test_state.c
    test_countdown.c
    test_format.c
    test_validation.c
    test_alert.c
    test_quiet.c
    test_resume.c)
target_link_libraries(test_brew_model PRIVATE brew_model)
target_compile_options(test_brew_model PRIVATE -Wall -Wextra -Werror -pedantic)

enable_testing()
add_test(NAME brew_model COMMAND test_brew_model)
