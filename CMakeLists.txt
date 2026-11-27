# SPDX-License-Identifier: BSD-2-Clause

cmake_minimum_required(VERSION 3.16)

# Version is defined once, in the public header.
file(STRINGS "${CMAKE_CURRENT_SOURCE_DIR}/include/apvrtp/apvrtp.h" _apvrtp_version_lines
    REGEX "^#define APVRTP_VERSION_(MAJOR|MINOR|PATCH) ")
foreach(_line IN LISTS _apvrtp_version_lines)
    string(REGEX REPLACE "^#define APVRTP_VERSION_([A-Z]+) ([0-9]+).*" "\\1;\\2" _pair "${_line}")
    list(GET _pair 0 _key)
    list(GET _pair 1 _value)
    set(_apvrtp_version_${_key} ${_value})
endforeach()

project(apvrtp
    VERSION ${_apvrtp_version_MAJOR}.${_apvrtp_version_MINOR}.${_apvrtp_version_PATCH}
    DESCRIPTION "RTP payload format for APV"
    LANGUAGES C)

include(GNUInstallDirs)
include(CMakePackageConfigHelpers)

if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
    set(_apvrtp_top_level ON)
else()
    set(_apvrtp_top_level OFF)
endif()

option(APVRTP_BUILD_TESTS "Build unit tests" ${_apvrtp_top_level})
option(APVRTP_WARNINGS_AS_ERRORS "Treat compiler warnings as errors" OFF)
set(APVRTP_SANITIZE "" CACHE STRING
    "Comma-separated sanitizers for library and tests, e.g. address,undefined")

add_library(apvrtp
    src/version.c
)
add_library(apvrtp::apvrtp ALIAS apvrtp)

target_include_directories(apvrtp PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
    $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>)

set_target_properties(apvrtp PROPERTIES
    C_STANDARD 99
    C_STANDARD_REQUIRED ON
    C_EXTENSIONS OFF
    C_VISIBILITY_PRESET hidden
    VERSION ${PROJECT_VERSION}
    SOVERSION ${PROJECT_VERSION_MAJOR})

if(BUILD_SHARED_LIBS)
    target_compile_definitions(apvrtp PRIVATE APVRTP_BUILDING)
    set(_apvrtp_pc_cflags "")
else()
    target_compile_definitions(apvrtp PUBLIC APVRTP_STATIC)
    set(_apvrtp_pc_cflags " -DAPVRTP_STATIC")
endif()

if(MSVC)
    target_compile_options(apvrtp PRIVATE /W4)
    if(APVRTP_WARNINGS_AS_ERRORS)
        target_compile_options(apvrtp PRIVATE /WX)
    endif()
else()
    target_compile_options(apvrtp PRIVATE -Wall -Wextra -Wpedantic -Wshadow
        -Wconversion -Wstrict-prototypes -Wmissing-prototypes)
    if(APVRTP_WARNINGS_AS_ERRORS)
        target_compile_options(apvrtp PRIVATE -Werror)
    endif()
endif()

if(APVRTP_SANITIZE)
    target_compile_options(apvrtp PUBLIC -fsanitize=${APVRTP_SANITIZE} -fno-omit-frame-pointer)
    target_link_options(apvrtp PUBLIC -fsanitize=${APVRTP_SANITIZE})
endif()

if(APVRTP_BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()

# Install: library, header, CMake package config, pkg-config file.

install(TARGETS apvrtp
    EXPORT apvrtpTargets
    ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR}
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
install(DIRECTORY include/apvrtp DESTINATION ${CMAKE_INSTALL_INCLUDEDIR})

set(_apvrtp_cmake_dir ${CMAKE_INSTALL_LIBDIR}/cmake/apvrtp)
install(EXPORT apvrtpTargets
    NAMESPACE apvrtp::
    DESTINATION ${_apvrtp_cmake_dir})
configure_package_config_file(cmake/apvrtpConfig.cmake.in
    ${CMAKE_CURRENT_BINARY_DIR}/apvrtpConfig.cmake
    INSTALL_DESTINATION ${_apvrtp_cmake_dir})
write_basic_package_version_file(
    ${CMAKE_CURRENT_BINARY_DIR}/apvrtpConfigVersion.cmake
    COMPATIBILITY SameMinorVersion)
install(FILES
    ${CMAKE_CURRENT_BINARY_DIR}/apvrtpConfig.cmake
    ${CMAKE_CURRENT_BINARY_DIR}/apvrtpConfigVersion.cmake
    DESTINATION ${_apvrtp_cmake_dir})

configure_file(cmake/apvrtp.pc.in ${CMAKE_CURRENT_BINARY_DIR}/apvrtp.pc @ONLY)
install(FILES ${CMAKE_CURRENT_BINARY_DIR}/apvrtp.pc
    DESTINATION ${CMAKE_INSTALL_LIBDIR}/pkgconfig)
