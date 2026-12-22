cmake_minimum_required(VERSION 3.16)

project(jutrans_install_consumer LANGUAGES C)

set(CMAKE_C_STANDARD 99)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

find_package(jutrans-c 0.1 CONFIG REQUIRED)

if(NOT JUTRANS_CONSUMER_TARGET)
    message(FATAL_ERROR "JUTRANS_CONSUMER_TARGET is required")
endif()
if(NOT JUTRANS_CONSUMER_SOURCE)
    message(FATAL_ERROR "JUTRANS_CONSUMER_SOURCE is required")
endif()

add_executable(jutrans_consumer "${JUTRANS_CONSUMER_SOURCE}")
if(DEFINED JUTRANS_DECLARATION_ONLY_OVERRIDES AND
   NOT JUTRANS_DECLARATION_ONLY_OVERRIDES STREQUAL "")
    target_include_directories(
        jutrans_consumer
        BEFORE
        PRIVATE
            "${JUTRANS_DECLARATION_ONLY_OVERRIDES}"
    )
endif()
target_link_libraries(
    jutrans_consumer
    PRIVATE
        ${JUTRANS_CONSUMER_TARGET}
)

if(CMAKE_C_COMPILER_ID MATCHES "Clang|GNU")
    target_compile_options(
        jutrans_consumer
        PRIVATE
            -Wall
            -Wextra
            -Wpedantic
            -Werror
    )
endif()

enable_testing()
add_test(NAME jutrans_consumer COMMAND jutrans_consumer)
