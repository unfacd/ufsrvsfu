# Build:  cmake --preset debug && cmake --build --preset debug
cmake_minimum_required(VERSION 3.25)

set(PROJECT_NAME "ufsrvsfu")
#set(CMAKE_VERBOSE_MAKEFILE ON)

# project based cmake modules (use include(...module_file_name_))
set(CMAKE_MODULE_PATH ${CMAKE_CURRENT_SOURCE_DIR}/cmake-modules)

MACRO(getVersionPatchLevel name)
    SET(VERSION_REGEX "^#define ${name} (.+)$")
    FILE(STRINGS "${CMAKE_CURRENT_SOURCE_DIR}/src/include/version.h"
            VERSION_BIT REGEX ${VERSION_REGEX})
    STRING(REGEX REPLACE ${VERSION_REGEX} "\\1" ${name} "${VERSION_BIT}")
ENDMACRO(getVersionPatchLevel)

getVersionPatchLevel(UFSRV_MAJOR)
getVersionPatchLevel(UFSRV_MINOR)
getVersionPatchLevel(UFSRV_PATCH)
SET(VERSION "${UFSRV_MAJOR}.${UFSRV_MINOR}.${UFSRV_PATCH}")
MESSAGE("Detected ufsrv version: ${VERSION}")

project(${PROJECT_NAME} LANGUAGES C)
project(${PROJECT_NAME} VERSION "${VERSION}")

# ── Shared ufsrv build options (canonical cmake-modules/ufsrv_build_options.cmake) ─
list(PREPEND CMAKE_MODULE_PATH ${CMAKE_CURRENT_SOURCE_DIR}/cmake-modules)
set(UFSRV_C_WARNING_FLAGS
    -Wall -Wimplicit-fallthrough -Wno-unused-label -Wno-unused-variable
    -Wno-comment -Wno-nullability-completeness -Wno-unknown-attributes)
set(UFSRV_C_DEBUG_FLAGS_DEFAULT -ggdb3)
include(ufsrv_build_options)

option(UFSRV_ENABLE_TESTS "Enable the C++ test harness via Google Test" OFF)

if(UFSRV_ENABLE_TESTS)
    # Production is C-only; C++ exists solely for the gtest harness.
    enable_language(CXX)
    set(CMAKE_CXX_STANDARD 17)
    set(CMAKE_CXX_STANDARD_REQUIRED ON)
    set(CMAKE_CXX_EXTENSIONS OFF)
endif()

add_compile_definitions(
        HAVE_CONFIG_UFSRVSFU_H HAVE_CONFIG_UFSRVCORELIB_H
)

# ── Debug verbosity ─────────────────────────────────────────────────────────
# L3 implies L2, and either implies the base debug build switch.
option(UFSRVSFU_DEBUG_BUILD_L2 "Verbose level-2 debug logging" OFF)
option(UFSRVSFU_DEBUG_BUILD_L3 "Very verbose level-3 debug logging (per-object traces)" OFF)
if(CMAKE_BUILD_TYPE STREQUAL "Debug")
    set(UFSRVSFU_DEBUG_BUILD 1)
else()
    set(UFSRVSFU_DEBUG_BUILD 0)
endif()
if(UFSRVSFU_DEBUG_BUILD_L3)
    set(UFSRVSFU_DEBUG_L3 1)
    set(UFSRVSFU_DEBUG_L2 1)
else()
    set(UFSRVSFU_DEBUG_L3 0)
    if(UFSRVSFU_DEBUG_BUILD_L2)
        set(UFSRVSFU_DEBUG_L2 1)
    else()
        set(UFSRVSFU_DEBUG_L2 0)
    endif()
endif()
if(UFSRVSFU_DEBUG_L2 OR UFSRVSFU_DEBUG_L3)
    set(UFSRVSFU_DEBUG_BUILD 1)
endif()
add_compile_definitions(UFSRVSFU_DEBUG_BUILD=${UFSRVSFU_DEBUG_BUILD}
                        UFSRVSFU_DEBUG_BUILD_L2=${UFSRVSFU_DEBUG_L2}
                        UFSRVSFU_DEBUG_BUILD_L3=${UFSRVSFU_DEBUG_L3})

include(config_defaults_definitions)
find_path(VALGRIND_INCLUDE_DIR valgrind/valgrind.h
    HINTS ${VALGRIND_ROOT}/include /opt/include)
include(CheckIncludeFile)
if(VALGRIND_INCLUDE_DIR)
    set(CMAKE_REQUIRED_INCLUDES "${VALGRIND_INCLUDE_DIR}")
endif()
check_include_file(valgrind/valgrind.h HAVE_VALGRIND)
check_include_file(valgrind/drd.h HAVE_VALGRIND_DRD)
check_include_file(valgrind/memcheck.h HAVE_VALGRIND_MEMCHECK)
unset(CMAKE_REQUIRED_INCLUDES)

configure_file(
        ${CMAKE_CURRENT_SOURCE_DIR}/config_ufsrvsfu.h.in
        ${CMAKE_CURRENT_BINARY_DIR}/config_ufsrvsfu.h
        @ONLY
)

# Generated config header lands in the build root; make it reachable to every
# target that does #include <config_ufsrvsfu.h> under HAVE_CONFIG_UFSRVSFU_H.
include_directories(${CMAKE_BINARY_DIR})

# ── Stage the Lua schemas into the build tree ───────────────────────────────
# Corelib's config helpers resolve the schemas under <build>/etc/lua; a local
# run points -C at a tree that holds both etc/lua and the config it renders.
get_filename_component(_ufsrv_core_source "${CMAKE_CURRENT_SOURCE_DIR}/../ufsrvcorelib" ABSOLUTE)
file(MAKE_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/etc/lua")
foreach(_schema core_schema_ufsrv.lua core_schema_validator.lua)
    configure_file("${_ufsrv_core_source}/etc/${_schema}" "etc/lua/${_schema}" COPYONLY)
endforeach()
configure_file(etc/adjunct_schema_ufsrvsfu.lua etc/lua/adjunct_schema_ufsrvsfu.lua COPYONLY)

include(ufsrv_companion)

# ── IDE-only source indexing for system-installed companions ────────────────
# A system-installed companion contributes headers and a binary, never its .c
# files, so CLion has no definition to navigate to. Each companion's sibling
# checkout is registered under a throw-away OBJECT target that is never linked
# and never built — see cmake-modules/ufsrv_companion_ide_sources.cmake.
include(ufsrv_companion_ide_sources)
ufsrv_companion_ide_sources(uflib)
ufsrv_companion_ide_sources(ufsrvcorelib)

if(UFSRV_ENABLE_TESTS)
    include(FetchContent)
    FetchContent_Declare(
        googletest
        GIT_REPOSITORY https://github.com/google/googletest.git
        GIT_TAG release-1.12.0
    )
    set(BUILD_GMOCK OFF CACHE BOOL "" FORCE)
    set(INSTALL_GTEST OFF CACHE BOOL "" FORCE)
    FetchContent_MakeAvailable(googletest)
    enable_testing()
    add_subdirectory(tests)
endif()

# ── Local flow probe (tests/integration) ────────────────────────────────────
# The publisher/subscriber probe driven by tests/integration/run_local_flow.sh.
# It needs the libsrtp v3 API; without it the probe is skipped and the server
# build is unaffected.
option(UFSRV_BUILD_SFU_TEST_CLIENT "Build the local SFU flow probe (tests/integration)" ON)
if(UFSRV_BUILD_SFU_TEST_CLIENT)
    add_subdirectory(tests/integration)
endif()

if(_have_companion_libs)
    add_subdirectory(src)
else()
    list(JOIN _missing_companion_libs ", " _missing_str)
    message(FATAL_ERROR
        "ufsrvsfu: ${_missing_str} did not resolve under provider '${UFSRV_COMPANION_PROVIDER}'.\n"
        "  Install the companion libraries into CMAKE_PREFIX_PATH.")
endif()
