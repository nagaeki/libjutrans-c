cmake_minimum_required(VERSION 3.16)

project(
    libjutrans-c
    VERSION 0.1.0
    LANGUAGES C
)

set(CMAKE_C_STANDARD 99)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

find_path(JSON_C_INCLUDE_DIR json-c/json.h REQUIRED)
find_library(JSON_C_LIBRARY NAMES json-c REQUIRED)

add_library(jutrans_objects OBJECT src/jutrans_impl.c)
target_include_directories(
    jutrans_objects
    PRIVATE
        "${PROJECT_SOURCE_DIR}/include"
        "${JSON_C_INCLUDE_DIR}"
)
target_compile_definitions(jutrans_objects PRIVATE JUTRANS_BUILD_SHARED)

add_library(jutrans SHARED $<TARGET_OBJECTS:jutrans_objects>)
target_include_directories(
    jutrans
    PUBLIC
        $<BUILD_INTERFACE:${PROJECT_SOURCE_DIR}/include>
        $<INSTALL_INTERFACE:include>
)
target_link_libraries(jutrans PRIVATE "${JSON_C_LIBRARY}")
set_target_properties(
    jutrans
    PROPERTIES
        VERSION "${PROJECT_VERSION}"
        SOVERSION 1
        C_VISIBILITY_PRESET hidden
        VISIBILITY_INLINES_HIDDEN YES
)

option(JUTRANS_BUILD_STATIC "Build libjutrans.a from the same object code" OFF)

if(JUTRANS_BUILD_STATIC)
    add_library(jutrans_static STATIC $<TARGET_OBJECTS:jutrans_objects>)
    target_include_directories(
        jutrans_static
        PUBLIC
            $<BUILD_INTERFACE:${PROJECT_SOURCE_DIR}/include>
            $<INSTALL_INTERFACE:include>
    )
    target_link_libraries(jutrans_static PRIVATE "${JSON_C_LIBRARY}")
    set_target_properties(jutrans_static PROPERTIES OUTPUT_NAME jutrans)
endif()

if(CMAKE_C_COMPILER_ID MATCHES "Clang|GNU")
    target_compile_options(
        jutrans_objects
        PRIVATE
            -Wall
            -Wextra
            -Wpedantic
            -Werror
    )
endif()

include(CTest)

if(BUILD_TESTING)
    add_executable(jutrans_tests tests/test_jutrans.c)
    target_link_libraries(jutrans_tests PRIVATE jutrans)
    add_test(NAME jutrans_tests COMMAND jutrans_tests)

    add_executable(
        jutrans_declaration_consumer
        tests/declaration_consumer.c
    )
    target_link_libraries(jutrans_declaration_consumer PRIVATE jutrans)
    add_test(
        NAME jutrans_declaration_consumer
        COMMAND jutrans_declaration_consumer
    )

    set(
        JUTRANS_PUBLIC_HEADERS
        plan
        result
        config
        request
        firewall
        iptables
        jutrans
    )
    foreach(JUTRANS_HEADER_NAME IN LISTS JUTRANS_PUBLIC_HEADERS)
        add_library(
            jutrans_declaration_${JUTRANS_HEADER_NAME}
            OBJECT
            tests/declaration_header.c
        )
        target_include_directories(
            jutrans_declaration_${JUTRANS_HEADER_NAME}
            PRIVATE
                "${PROJECT_SOURCE_DIR}/include"
        )
        target_compile_definitions(
            jutrans_declaration_${JUTRANS_HEADER_NAME}
            PRIVATE
                "JUTRANS_HEADER=<jutrans/${JUTRANS_HEADER_NAME}.h>"
        )
        if(CMAKE_C_COMPILER_ID MATCHES "Clang|GNU")
            target_compile_options(
                jutrans_declaration_${JUTRANS_HEADER_NAME}
                PRIVATE
                    -Wall
                    -Wextra
                    -Wpedantic
                    -Werror
            )
        endif()
    endforeach()

    if(CMAKE_C_COMPILER_ID MATCHES "Clang|GNU")
        target_compile_options(
            jutrans_tests
            PRIVATE
                -Wall
                -Wextra
                -Wpedantic
                -Werror
        )
        target_compile_options(
            jutrans_declaration_consumer
            PRIVATE
                -Wall
                -Wextra
                -Wpedantic
                -Werror
        )
    endif()
endif()
