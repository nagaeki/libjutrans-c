foreach(
    variable
    IN ITEMS
        JUTRANS_SOURCE_DIR
        JUTRANS_BUILD_DIR
        JUTRANS_TEST_ROOT
        JUTRANS_INSTALL_LIBDIR
        JUTRANS_PC_INSTALL_DIR
        JUTRANS_C_COMPILER
        JUTRANS_PACKAGE_KIND
        JUTRANS_PKG_CONFIG
)
    if(NOT DEFINED ${variable} OR "${${variable}}" STREQUAL "")
        message(FATAL_ERROR "${variable} is required")
    endif()
endforeach()

set(
    JUTRANS_INSTALL_PREFIX
    "${JUTRANS_TEST_ROOT}/pkg-config-${JUTRANS_PACKAGE_KIND}-install"
)
set(
    JUTRANS_CONSUMER_EXECUTABLE
    "${JUTRANS_TEST_ROOT}/pkg-config-${JUTRANS_PACKAGE_KIND}-consumer${JUTRANS_EXECUTABLE_SUFFIX}"
)

set(JUTRANS_INSTALL_COMMAND
    "${CMAKE_COMMAND}" --install "${JUTRANS_BUILD_DIR}"
    --prefix "${JUTRANS_INSTALL_PREFIX}"
)
if(DEFINED JUTRANS_BUILD_CONFIG AND NOT "${JUTRANS_BUILD_CONFIG}" STREQUAL "")
    list(APPEND JUTRANS_INSTALL_COMMAND --config "${JUTRANS_BUILD_CONFIG}")
endif()
execute_process(
    COMMAND ${JUTRANS_INSTALL_COMMAND}
    RESULT_VARIABLE JUTRANS_RESULT
)
if(NOT JUTRANS_RESULT EQUAL 0)
    message(FATAL_ERROR "Installing libjutrans-c failed")
endif()

if(JUTRANS_PACKAGE_KIND STREQUAL "static")
    file(
        GLOB
        JUTRANS_INSTALLED_LIBRARIES
        "${JUTRANS_INSTALL_PREFIX}/${JUTRANS_INSTALL_LIBDIR}/libjutrans.*"
    )
    foreach(JUTRANS_INSTALLED_LIBRARY IN LISTS JUTRANS_INSTALLED_LIBRARIES)
        get_filename_component(
            JUTRANS_INSTALLED_LIBRARY_NAME
            "${JUTRANS_INSTALLED_LIBRARY}"
            NAME
        )
        if(NOT JUTRANS_INSTALLED_LIBRARY_NAME MATCHES "\\.a$")
            file(REMOVE "${JUTRANS_INSTALLED_LIBRARY}")
        endif()
    endforeach()
endif()

set(
    JUTRANS_PC_DIR
    "${JUTRANS_INSTALL_PREFIX}/${JUTRANS_PC_INSTALL_DIR}"
)
if(DEFINED ENV{PKG_CONFIG_PATH} AND NOT "$ENV{PKG_CONFIG_PATH}" STREQUAL "")
    set(
        JUTRANS_PKG_CONFIG_PATH
        "${JUTRANS_PC_DIR}:$ENV{PKG_CONFIG_PATH}"
    )
else()
    set(JUTRANS_PKG_CONFIG_PATH "${JUTRANS_PC_DIR}")
endif()

set(JUTRANS_PKG_CONFIG_ARGS --cflags --libs)
if(JUTRANS_PACKAGE_KIND STREQUAL "static")
    set(JUTRANS_PKG_CONFIG_ARGS --static --cflags --libs)
endif()
execute_process(
    COMMAND
        "${CMAKE_COMMAND}" -E env
        "PKG_CONFIG_PATH=${JUTRANS_PKG_CONFIG_PATH}"
        "${JUTRANS_PKG_CONFIG}"
        ${JUTRANS_PKG_CONFIG_ARGS}
        libjutrans-c
    OUTPUT_VARIABLE JUTRANS_PKG_CONFIG_OUTPUT
    ERROR_VARIABLE JUTRANS_PKG_CONFIG_ERROR
    RESULT_VARIABLE JUTRANS_RESULT
)
if(NOT JUTRANS_RESULT EQUAL 0)
    message(
        FATAL_ERROR
        "pkg-config failed: ${JUTRANS_PKG_CONFIG_ERROR}"
    )
endif()

separate_arguments(
    JUTRANS_PKG_CONFIG_FLAGS
    NATIVE_COMMAND
    "${JUTRANS_PKG_CONFIG_OUTPUT}"
)
execute_process(
    COMMAND
        "${JUTRANS_C_COMPILER}"
        -std=c99
        -Wall
        -Wextra
        -Wpedantic
        -Werror
        -o "${JUTRANS_CONSUMER_EXECUTABLE}"
        "${JUTRANS_SOURCE_DIR}/tests/declaration_consumer.c"
        ${JUTRANS_PKG_CONFIG_FLAGS}
    RESULT_VARIABLE JUTRANS_RESULT
)
if(NOT JUTRANS_RESULT EQUAL 0)
    message(FATAL_ERROR "Building the pkg-config consumer failed")
endif()

set(JUTRANS_RUNTIME_LIBRARY_PATH
    "${JUTRANS_INSTALL_PREFIX}/${JUTRANS_INSTALL_LIBDIR}"
)
if(APPLE)
    set(JUTRANS_RUNTIME_ENV
        "DYLD_LIBRARY_PATH=${JUTRANS_RUNTIME_LIBRARY_PATH}:$ENV{DYLD_LIBRARY_PATH}"
    )
else()
    set(JUTRANS_RUNTIME_ENV
        "LD_LIBRARY_PATH=${JUTRANS_RUNTIME_LIBRARY_PATH}:$ENV{LD_LIBRARY_PATH}"
    )
endif()
execute_process(
    COMMAND
        "${CMAKE_COMMAND}" -E env
        "${JUTRANS_RUNTIME_ENV}"
        "${JUTRANS_CONSUMER_EXECUTABLE}"
    RESULT_VARIABLE JUTRANS_RESULT
)
if(NOT JUTRANS_RESULT EQUAL 0)
    message(FATAL_ERROR "Running the pkg-config consumer failed")
endif()
