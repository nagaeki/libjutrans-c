cmake_minimum_required(VERSION 3.16)

project(
    libjutrans-c
    VERSION 0.1.0
    LANGUAGES C
)

include(GNUInstallDirs)
include(CMakePackageConfigHelpers)

set(CMAKE_C_STANDARD 99)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

option(JUTRANS_BUILD_STATIC "Build libjutrans.a from the same object code" OFF)
option(
    JUTRANS_USE_BUNDLED_LIBJUCONF
    "Build libjuconf-c from the external/libjuconf-c submodule"
    ON
)

find_package(json-c CONFIG QUIET)
if(TARGET json-c::json-c)
    set(JUTRANS_JSON_C_LIBRARIES json-c::json-c)
else()
    find_path(JSON_C_INCLUDE_DIR json-c/json.h REQUIRED)
    find_library(JSON_C_LIBRARY NAMES json-c REQUIRED)
    add_library(json-c::json-c UNKNOWN IMPORTED)
    set_target_properties(
        json-c::json-c
        PROPERTIES
            IMPORTED_LOCATION "${JSON_C_LIBRARY}"
            INTERFACE_INCLUDE_DIRECTORIES "${JSON_C_INCLUDE_DIR}"
    )
    set(JUTRANS_JSON_C_LIBRARIES json-c::json-c)
endif()

if(JUTRANS_USE_BUNDLED_LIBJUCONF)
    set(
        JUTRANS_JUCONF_SOURCE_DIR
        "${CMAKE_CURRENT_SOURCE_DIR}/external/libjuconf-c"
    )
    if(NOT EXISTS "${JUTRANS_JUCONF_SOURCE_DIR}/CMakeLists.txt")
        message(
            FATAL_ERROR
            "libjuconf-c submodule is missing; run "
            "`git submodule update --init --recursive` or configure with "
            "-DJUTRANS_USE_BUNDLED_LIBJUCONF=OFF"
        )
    endif()
    set(
        JUCONF_BUILD_SHARED
        ON
        CACHE BOOL "Build the bundled shared libjuconf library"
        FORCE
    )
    set(
        JUCONF_BUILD_STATIC
        ${JUTRANS_BUILD_STATIC}
        CACHE BOOL "Build the bundled static libjuconf archive"
        FORCE
    )
    add_subdirectory(
        "${JUTRANS_JUCONF_SOURCE_DIR}"
        "${CMAKE_CURRENT_BINARY_DIR}/external/libjuconf-c"
    )
else()
    find_package(juconf-c 0.1 CONFIG REQUIRED)
endif()

if(NOT TARGET juconf::juconf)
    message(FATAL_ERROR "juconf-c does not provide juconf::juconf")
endif()
if(JUTRANS_BUILD_STATIC)
    if(NOT TARGET juconf::juconf_static)
        message(
            FATAL_ERROR
            "Building jutrans::jutrans_static requires "
            "juconf::juconf_static"
        )
    endif()
    set(JUTRANS_STATIC_JUCONF_TARGET juconf::juconf_static)
else()
    set(JUTRANS_STATIC_JUCONF_TARGET juconf::juconf)
endif()

add_library(jutrans_objects OBJECT src/jutrans_impl.c)
target_include_directories(
    jutrans_objects
    PRIVATE
        "${PROJECT_SOURCE_DIR}/include"
)
target_compile_definitions(jutrans_objects PRIVATE JUTRANS_BUILD_SHARED)
target_link_libraries(
    jutrans_objects
    PRIVATE
        ${JUTRANS_JSON_C_LIBRARIES}
        juconf::juconf
)
set_target_properties(
    jutrans_objects
    PROPERTIES
        C_VISIBILITY_PRESET hidden
        VISIBILITY_INLINES_HIDDEN YES
)

add_library(jutrans SHARED $<TARGET_OBJECTS:jutrans_objects>)
target_include_directories(
    jutrans
    PUBLIC
        $<BUILD_INTERFACE:${PROJECT_SOURCE_DIR}/include>
        $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>
)
target_link_libraries(
    jutrans
    PUBLIC
        juconf::juconf
    PRIVATE
        ${JUTRANS_JSON_C_LIBRARIES}
)
set_target_properties(
    jutrans
    PROPERTIES
        VERSION "${PROJECT_VERSION}"
        SOVERSION 1
)

if(JUTRANS_BUILD_STATIC)
    add_library(jutrans_static STATIC $<TARGET_OBJECTS:jutrans_objects>)
    target_include_directories(
        jutrans_static
        PUBLIC
            $<BUILD_INTERFACE:${PROJECT_SOURCE_DIR}/include>
            $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>
    )
    target_link_libraries(
        jutrans_static
        PUBLIC
            ${JUTRANS_STATIC_JUCONF_TARGET}
        PRIVATE
            ${JUTRANS_JSON_C_LIBRARIES}
    )
    set_target_properties(jutrans_static PROPERTIES OUTPUT_NAME jutrans)
endif()

function(jutrans_enable_warnings target)
    if(CMAKE_C_COMPILER_ID MATCHES "Clang|GNU")
        target_compile_options(
            ${target}
            PRIVATE
                -Wall
                -Wextra
                -Wpedantic
                -Werror
        )
    endif()
endfunction()

jutrans_enable_warnings(jutrans_objects)

set(
    JUTRANS_INSTALL_TARGETS
    jutrans
)
if(TARGET jutrans_static)
    list(APPEND JUTRANS_INSTALL_TARGETS jutrans_static)
endif()

install(
    TARGETS ${JUTRANS_INSTALL_TARGETS}
    EXPORT jutrans-targets
    RUNTIME DESTINATION "${CMAKE_INSTALL_BINDIR}"
    LIBRARY DESTINATION "${CMAKE_INSTALL_LIBDIR}"
    ARCHIVE DESTINATION "${CMAKE_INSTALL_LIBDIR}"
)
install(
    DIRECTORY include/jutrans
    DESTINATION "${CMAKE_INSTALL_INCLUDEDIR}"
)

set(
    JUTRANS_CMAKE_INSTALL_DIR
    "${CMAKE_INSTALL_LIBDIR}/cmake/jutrans-c"
)
configure_package_config_file(
    "${PROJECT_SOURCE_DIR}/cmake/jutrans-c-config.cmake.in"
    "${PROJECT_BINARY_DIR}/jutrans-c-config.cmake"
    INSTALL_DESTINATION "${JUTRANS_CMAKE_INSTALL_DIR}"
)
write_basic_package_version_file(
    "${PROJECT_BINARY_DIR}/jutrans-c-config-version.cmake"
    VERSION "${PROJECT_VERSION}"
    COMPATIBILITY SameMajorVersion
)
install(
    FILES
        "${PROJECT_BINARY_DIR}/jutrans-c-config.cmake"
        "${PROJECT_BINARY_DIR}/jutrans-c-config-version.cmake"
    DESTINATION "${JUTRANS_CMAKE_INSTALL_DIR}"
)
install(
    EXPORT jutrans-targets
    FILE jutrans-targets.cmake
    NAMESPACE jutrans::
    DESTINATION "${JUTRANS_CMAKE_INSTALL_DIR}"
)

set(JUTRANS_PC_INSTALL_DIR "${CMAKE_INSTALL_LIBDIR}/pkgconfig")
if(IS_ABSOLUTE "${JUTRANS_PC_INSTALL_DIR}")
    set(JUTRANS_PC_PREFIX "${CMAKE_INSTALL_PREFIX}")
else()
    string(
        REPLACE "/" ";" JUTRANS_PC_INSTALL_DIR_PARTS
        "${JUTRANS_PC_INSTALL_DIR}"
    )
    list(LENGTH JUTRANS_PC_INSTALL_DIR_PARTS JUTRANS_PC_INSTALL_DIR_DEPTH)
    set(JUTRANS_PC_RELATIVE_PREFIX "")
    foreach(
        JUTRANS_PC_PART_INDEX
        RANGE 1 ${JUTRANS_PC_INSTALL_DIR_DEPTH}
    )
        string(APPEND JUTRANS_PC_RELATIVE_PREFIX "../")
    endforeach()
    string(
        REGEX REPLACE "/$" ""
        JUTRANS_PC_RELATIVE_PREFIX
        "${JUTRANS_PC_RELATIVE_PREFIX}"
    )
    set(
        JUTRANS_PC_PREFIX
        "\${pcfiledir}/${JUTRANS_PC_RELATIVE_PREFIX}"
    )
endif()
if(IS_ABSOLUTE "${CMAKE_INSTALL_LIBDIR}")
    set(JUTRANS_PC_LIBDIR "${CMAKE_INSTALL_LIBDIR}")
else()
    set(JUTRANS_PC_LIBDIR "\${exec_prefix}/${CMAKE_INSTALL_LIBDIR}")
endif()
if(IS_ABSOLUTE "${CMAKE_INSTALL_INCLUDEDIR}")
    set(JUTRANS_PC_INCLUDEDIR "${CMAKE_INSTALL_INCLUDEDIR}")
else()
    set(JUTRANS_PC_INCLUDEDIR "\${prefix}/${CMAKE_INSTALL_INCLUDEDIR}")
endif()

configure_file(
    "${PROJECT_SOURCE_DIR}/cmake/libjutrans-c.pc.in"
    "${PROJECT_BINARY_DIR}/libjutrans-c.pc"
    @ONLY
)
install(
    FILES "${PROJECT_BINARY_DIR}/libjutrans-c.pc"
    DESTINATION "${JUTRANS_PC_INSTALL_DIR}"
)

include(CTest)

if(BUILD_TESTING)
    function(jutrans_add_test name source)
        add_executable(${name} ${source})
        target_link_libraries(${name} PRIVATE jutrans)
        jutrans_enable_warnings(${name})
        add_test(NAME ${name} COMMAND ${name})
    endfunction()

    jutrans_add_test(jutrans_tests tests/test_jutrans.c)
    jutrans_add_test(jutrans_plan_tests tests/test_plan.c)
    jutrans_add_test(jutrans_result_tests tests/test_result.c)
    jutrans_add_test(jutrans_config_tests tests/test_config.c)
    jutrans_add_test(jutrans_request_tests tests/test_request.c)
    jutrans_add_test(jutrans_firewall_tests tests/test_firewall.c)
    jutrans_add_test(jutrans_iptables_tests tests/test_iptables.c)

    add_executable(
        jutrans_declaration_consumer
        tests/declaration_consumer.c
    )
    target_include_directories(
        jutrans_declaration_consumer
        BEFORE
        PRIVATE
            "${PROJECT_SOURCE_DIR}/tests/declaration-only-overrides"
    )
    target_link_libraries(jutrans_declaration_consumer PRIVATE jutrans)
    jutrans_enable_warnings(jutrans_declaration_consumer)
    add_test(
        NAME jutrans_declaration_consumer
        COMMAND jutrans_declaration_consumer
    )

    add_executable(jutrans_header_only_tests tests/test_jutrans.c)
    target_include_directories(
        jutrans_header_only_tests
        PRIVATE
            "${PROJECT_SOURCE_DIR}/include"
    )
    target_compile_definitions(
        jutrans_header_only_tests
        PRIVATE
            JUTRANS_IMPLEMENTATION
    )
    target_link_libraries(
        jutrans_header_only_tests
        PRIVATE
            ${JUTRANS_JSON_C_LIBRARIES}
            juconf::juconf
    )
    jutrans_enable_warnings(jutrans_header_only_tests)
    add_test(
        NAME jutrans_header_only_tests
        COMMAND jutrans_header_only_tests
    )

    set(
        JUTRANS_PUBLIC_HEADERS
        plan
        result
        config
        request
        firewall
        firewall/actions
        firewall/match
        firewall/terms
        firewall/filters
        firewall/attachments
        iptables
        jutrans
    )
    foreach(JUTRANS_HEADER_NAME IN LISTS JUTRANS_PUBLIC_HEADERS)
        string(
            REPLACE "/" "_"
            JUTRANS_HEADER_TARGET_NAME
            "${JUTRANS_HEADER_NAME}"
        )
        add_library(
            jutrans_declaration_${JUTRANS_HEADER_TARGET_NAME}
            OBJECT
            tests/declaration_header.c
        )
        target_include_directories(
            jutrans_declaration_${JUTRANS_HEADER_TARGET_NAME}
            BEFORE
            PRIVATE
                "${PROJECT_SOURCE_DIR}/include"
                "${PROJECT_SOURCE_DIR}/tests/declaration-only-overrides"
        )
        target_compile_definitions(
            jutrans_declaration_${JUTRANS_HEADER_TARGET_NAME}
            PRIVATE
                "JUTRANS_HEADER=<jutrans/${JUTRANS_HEADER_NAME}.h>"
        )
        target_link_libraries(
            jutrans_declaration_${JUTRANS_HEADER_TARGET_NAME}
            PRIVATE
                juconf::juconf
        )
        jutrans_enable_warnings(
            jutrans_declaration_${JUTRANS_HEADER_TARGET_NAME}
        )
    endforeach()

    function(jutrans_add_implementation_closure name header)
        set(target "jutrans_implementation_${name}")
        add_executable(
            ${target}
            tests/implementation_closure.c
        )
        target_include_directories(
            ${target}
            PRIVATE
                "${PROJECT_SOURCE_DIR}/include"
        )
        target_compile_definitions(
            ${target}
            PRIVATE
                "JUTRANS_HEADER=<jutrans/${header}.h>"
                ${ARGN}
        )
        target_link_libraries(
            ${target}
            PRIVATE
                ${JUTRANS_JSON_C_LIBRARIES}
                juconf::juconf
        )
        jutrans_enable_warnings(${target})
        add_test(NAME ${target} COMMAND ${target})
    endfunction()

    jutrans_add_implementation_closure(
        plan
        plan
        JUTRANS_PLAN_IMPLEMENTATION
    )
    jutrans_add_implementation_closure(
        result
        result
        JUTRANS_PLAN_IMPLEMENTATION
        JUTRANS_RESULT_IMPLEMENTATION
    )
    jutrans_add_implementation_closure(
        config
        config
        JUTRANS_PLAN_IMPLEMENTATION
        JUTRANS_RESULT_IMPLEMENTATION
        JUTRANS_CONFIG_IMPLEMENTATION
    )
    jutrans_add_implementation_closure(
        request
        request
        JUTRANS_PLAN_IMPLEMENTATION
        JUTRANS_RESULT_IMPLEMENTATION
        JUTRANS_REQUEST_IMPLEMENTATION
    )
    jutrans_add_implementation_closure(
        firewall
        firewall
        JUTRANS_PLAN_IMPLEMENTATION
        JUTRANS_RESULT_IMPLEMENTATION
        JUTRANS_CONFIG_IMPLEMENTATION
        JUTRANS_FIREWALL_IMPLEMENTATION
    )
    jutrans_add_implementation_closure(
        iptables
        iptables
        JUTRANS_PLAN_IMPLEMENTATION
        JUTRANS_RESULT_IMPLEMENTATION
        JUTRANS_CONFIG_IMPLEMENTATION
        JUTRANS_REQUEST_IMPLEMENTATION
        JUTRANS_FIREWALL_IMPLEMENTATION
        JUTRANS_IPTABLES_IMPLEMENTATION
    )
    jutrans_add_implementation_closure(
        aggregate
        jutrans
        JUTRANS_IMPLEMENTATION
    )

    if(JUTRANS_USE_BUNDLED_LIBJUCONF)
        set(JUTRANS_TEST_DEPENDENCY_CMAKE_DIR "")
        set(JUTRANS_TEST_DEPENDENCY_INCLUDE_DIR "")
        set(JUTRANS_TEST_DEPENDENCY_LIBDIR "")
        set(JUTRANS_TEST_DEPENDENCY_PKGCONFIG_DIR "")
    else()
        set(JUTRANS_TEST_DEPENDENCY_CMAKE_DIR "${juconf-c_DIR}")
        get_target_property(
            _jutrans_juconf_include_dirs
            juconf::juconf
            INTERFACE_INCLUDE_DIRECTORIES
        )
        set(JUTRANS_TEST_DEPENDENCY_INCLUDE_DIR "")
        foreach(_jutrans_juconf_include_dir
                IN LISTS _jutrans_juconf_include_dirs)
            if(EXISTS "${_jutrans_juconf_include_dir}/juconf/result.h")
                set(
                    JUTRANS_TEST_DEPENDENCY_INCLUDE_DIR
                    "${_jutrans_juconf_include_dir}"
                )
                break()
            endif()
        endforeach()
        unset(_jutrans_juconf_include_dirs)
        unset(_jutrans_juconf_include_dir)
        set(
            JUTRANS_TEST_DEPENDENCY_LIBDIR
            "$<TARGET_FILE_DIR:juconf::juconf>"
        )
        set(
            JUTRANS_TEST_DEPENDENCY_PKGCONFIG_DIR
            "$<TARGET_FILE_DIR:juconf::juconf>/pkgconfig"
        )
    endif()

    set(JUTRANS_TEST_ROOT "${CMAKE_CURRENT_BINARY_DIR}/test-consumers")

    add_test(
        NAME jutrans_cmake_shared_consumer
        COMMAND
            "${CMAKE_COMMAND}"
            "-DJUTRANS_SOURCE_DIR=${PROJECT_SOURCE_DIR}"
            "-DJUTRANS_BUILD_DIR=${PROJECT_BINARY_DIR}"
            "-DJUTRANS_TEST_ROOT=${JUTRANS_TEST_ROOT}"
            "-DJUTRANS_GENERATOR=${CMAKE_GENERATOR}"
            "-DJUTRANS_C_COMPILER=${CMAKE_C_COMPILER}"
            "-DJUTRANS_CTEST_COMMAND=${CMAKE_CTEST_COMMAND}"
            "-DJUTRANS_BUILD_CONFIG=$<CONFIG>"
            "-DJUTRANS_CONSUMER_TARGET=jutrans::jutrans"
            "-DJUTRANS_DEPENDENCY_CMAKE_DIR=${JUTRANS_TEST_DEPENDENCY_CMAKE_DIR}"
            -P "${PROJECT_SOURCE_DIR}/tests/run_cmake_consumer_test.cmake"
    )

    if(TARGET jutrans_static)
        add_test(
            NAME jutrans_cmake_static_consumer
            COMMAND
                "${CMAKE_COMMAND}"
                "-DJUTRANS_SOURCE_DIR=${PROJECT_SOURCE_DIR}"
                "-DJUTRANS_BUILD_DIR=${PROJECT_BINARY_DIR}"
                "-DJUTRANS_TEST_ROOT=${JUTRANS_TEST_ROOT}"
                "-DJUTRANS_GENERATOR=${CMAKE_GENERATOR}"
                "-DJUTRANS_C_COMPILER=${CMAKE_C_COMPILER}"
                "-DJUTRANS_CTEST_COMMAND=${CMAKE_CTEST_COMMAND}"
                "-DJUTRANS_BUILD_CONFIG=$<CONFIG>"
                "-DJUTRANS_CONSUMER_TARGET=jutrans::jutrans_static"
                "-DJUTRANS_DEPENDENCY_CMAKE_DIR=${JUTRANS_TEST_DEPENDENCY_CMAKE_DIR}"
                -P "${PROJECT_SOURCE_DIR}/tests/run_cmake_consumer_test.cmake"
        )
    endif()

    find_program(
        JUTRANS_PKG_CONFIG_EXECUTABLE
        NAMES pkg-config pkgconf
    )
    if(JUTRANS_PKG_CONFIG_EXECUTABLE AND UNIX)
        add_test(
            NAME jutrans_pkg_config_shared_consumer
            COMMAND
                "${CMAKE_COMMAND}"
                "-DJUTRANS_SOURCE_DIR=${PROJECT_SOURCE_DIR}"
                "-DJUTRANS_BUILD_DIR=${PROJECT_BINARY_DIR}"
                "-DJUTRANS_TEST_ROOT=${JUTRANS_TEST_ROOT}"
                "-DJUTRANS_BUILD_CONFIG=$<CONFIG>"
                "-DJUTRANS_INSTALL_LIBDIR=${CMAKE_INSTALL_LIBDIR}"
                "-DJUTRANS_PC_INSTALL_DIR=${JUTRANS_PC_INSTALL_DIR}"
                "-DJUTRANS_C_COMPILER=${CMAKE_C_COMPILER}"
                "-DJUTRANS_EXECUTABLE_SUFFIX=${CMAKE_EXECUTABLE_SUFFIX}"
                "-DJUTRANS_PACKAGE_KIND=shared"
                "-DJUTRANS_PKG_CONFIG=${JUTRANS_PKG_CONFIG_EXECUTABLE}"
                "-DJUTRANS_DEPENDENCY_INCLUDE_DIR=${JUTRANS_TEST_DEPENDENCY_INCLUDE_DIR}"
                "-DJUTRANS_DEPENDENCY_LIBDIR=${JUTRANS_TEST_DEPENDENCY_LIBDIR}"
                "-DJUTRANS_DEPENDENCY_PKGCONFIG_DIR=${JUTRANS_TEST_DEPENDENCY_PKGCONFIG_DIR}"
                -P "${PROJECT_SOURCE_DIR}/tests/run_pkg_config_consumer_test.cmake"
        )
        if(TARGET jutrans_static)
            add_test(
                NAME jutrans_pkg_config_static_consumer
                COMMAND
                    "${CMAKE_COMMAND}"
                    "-DJUTRANS_SOURCE_DIR=${PROJECT_SOURCE_DIR}"
                    "-DJUTRANS_BUILD_DIR=${PROJECT_BINARY_DIR}"
                    "-DJUTRANS_TEST_ROOT=${JUTRANS_TEST_ROOT}"
                    "-DJUTRANS_BUILD_CONFIG=$<CONFIG>"
                    "-DJUTRANS_INSTALL_LIBDIR=${CMAKE_INSTALL_LIBDIR}"
                    "-DJUTRANS_PC_INSTALL_DIR=${JUTRANS_PC_INSTALL_DIR}"
                    "-DJUTRANS_C_COMPILER=${CMAKE_C_COMPILER}"
                    "-DJUTRANS_EXECUTABLE_SUFFIX=${CMAKE_EXECUTABLE_SUFFIX}"
                    "-DJUTRANS_PACKAGE_KIND=static"
                    "-DJUTRANS_PKG_CONFIG=${JUTRANS_PKG_CONFIG_EXECUTABLE}"
                    "-DJUTRANS_DEPENDENCY_INCLUDE_DIR=${JUTRANS_TEST_DEPENDENCY_INCLUDE_DIR}"
                    "-DJUTRANS_DEPENDENCY_LIBDIR=${JUTRANS_TEST_DEPENDENCY_LIBDIR}"
                    "-DJUTRANS_DEPENDENCY_PKGCONFIG_DIR=${JUTRANS_TEST_DEPENDENCY_PKGCONFIG_DIR}"
                    -P "${PROJECT_SOURCE_DIR}/tests/run_pkg_config_consumer_test.cmake"
            )
        endif()
    else()
        message(
            STATUS
            "pkg-config not found; skipping pkg-config consumer tests"
        )
    endif()
endif()
