set(EXEC_NAME "ufsrvsfu")

add_executable(${EXEC_NAME}
    main.c
    protocol/protocol_sfu.c
    protocol/rest/protocol_rest.c
    protocol/rest/protocol_rest_routes.c
    protocol/rest/api_endpoint_conference_v1.c
    protocol/rest/api_endpoint_sfu_v1.c
    utils_console_handlers.c
    ufsrv_core/ufsrv_config/ufsrv_config_host.c
    ufsrv_core/ufsrv_config/ufsrv_config_stubs_accessor_defs.c
) # version.c added via target_sources below, after version generation

# ── Build-time version.c generation (always-fresh, build directory) ───────────
add_custom_target(${PROJECT_NAME}_version
    COMMAND chmod 755 ${CMAKE_CURRENT_SOURCE_DIR}/version.c.sh
    COMMAND ${CMAKE_CURRENT_SOURCE_DIR}/version.c.sh
    WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}
    BYPRODUCTS ${CMAKE_CURRENT_BINARY_DIR}/version.c
    COMMENT "Generating version.c with a fresh compilation timestamp"
    VERBATIM
)
set_source_files_properties(${CMAKE_CURRENT_BINARY_DIR}/version.c PROPERTIES GENERATED TRUE)
target_sources(${EXEC_NAME} PRIVATE ${CMAKE_CURRENT_BINARY_DIR}/version.c)
add_dependencies(${EXEC_NAME} ${PROJECT_NAME}_version)

target_include_directories(${EXEC_NAME} PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
target_include_directories(${EXEC_NAME} PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/include)

# ── Inject executable name as a compile-time string ─────────────────────────
target_compile_definitions(${EXEC_NAME} PRIVATE APP_NAME_INJECTED="${PROJECT_NAME}")

# Default config root; a run without -C falls back to it. The tree itself is
# staged by CMakeLists.txt at the top (etc/lua) and the sample stays in etc/.
target_compile_definitions(${EXEC_NAME} PRIVATE UFSRVSFU_CONFIG_DIR="${CMAKE_BINARY_DIR}")

# system libraries
find_package(Threads REQUIRED)
find_package(PkgConfig REQUIRED)
# json-c is used directly by main.c for the command-console responses.
pkg_check_modules(JSONC REQUIRED IMPORTED_TARGET json-c)

# ── Build-options + digest on the executable ─────────────────────────────────
ufsrv_apply_build_options(${EXEC_NAME})
ufsrv_build_summary(${EXEC_NAME})

target_link_libraries(${EXEC_NAME} PRIVATE
    ufsrv::companion
    Threads::Threads
    PkgConfig::JSONC
    BlocksRuntime
    bsd)

option(UFSRV_CONFIG_COMPOSE
    "Enable the ufsrv_config composition targets (clone, generate, install, verify)" ON)

if(UFSRV_CONFIG_COMPOSE)
    # One implementation of the pipeline lives in ufsrvcorelib and is exported by
    # its package config; this host carries only site data (ufsrv_config_site.cmake).
    if(NOT DEFINED ufsrvcorelib_HOST_MODULES_DIR OR ufsrvcorelib_HOST_MODULES_DIR STREQUAL "")
        message(FATAL_ERROR
            "ufsrv_config: ufsrvcorelib does not export ufsrvcorelib_HOST_MODULES_DIR.\n"
            "  Reinstall ufsrvcorelib (>= the release that ships cmake-modules/ufsrv_config/host).")
    endif()
    set(_UFSRV_CONFIG_HOST_MODULES_DIR "${ufsrvcorelib_HOST_MODULES_DIR}")

    include("${_UFSRV_CONFIG_HOST_MODULES_DIR}/ufsrv_config_clean_host.cmake")

    include("${_UFSRV_CONFIG_HOST_MODULES_DIR}/ufsrv_config_bootstrap_host.cmake")

    add_custom_target(ufsrv_config_compose_host
        COMMAND ${CMAKE_COMMAND}
            "-DUFSRV_CONFIG_SOURCE_DIR=${CMAKE_SOURCE_DIR}"
            "-DUFSRV_CONFIG_BINARY_DIR=${CMAKE_BINARY_DIR}"
            "-DUFSRV_CONFIG_C_COMPILER=${CMAKE_C_COMPILER}"
            "-DUFSRV_CONFIG_HOST_MODULES_DIR=${_UFSRV_CONFIG_HOST_MODULES_DIR}"
            "-DUFSRV_CONFIG_HOST_SITE_FILE=${CMAKE_SOURCE_DIR}/cmake-modules/ufsrv_config/host/ufsrv_config_site.cmake"
            -P "${_UFSRV_CONFIG_HOST_MODULES_DIR}/ufsrv_config_compose_host.cmake"
        COMMENT "ufsrv_config: compose (clone → generate → compose → deep-install → rewrite)"
        VERBATIM)

    add_custom_target(ufsrv_config_check_host
        COMMAND ${CMAKE_COMMAND}
            "-DUFSRV_CONFIG_SOURCE_DIR=${CMAKE_SOURCE_DIR}"
            -P "${_UFSRV_CONFIG_HOST_MODULES_DIR}/ufsrv_config_check_host.cmake"
        COMMENT "ufsrv_config: integrity check (deep tree complete)"
        VERBATIM)
    add_dependencies(${EXEC_NAME} ufsrv_config_check_host)
endif()

set(_UFSRV_CONFIG_DPR "${CMAKE_SOURCE_DIR}/src/ufsrv_core/ufsrv_config")
target_sources(${EXEC_NAME} PRIVATE
    "${_UFSRV_CONFIG_DPR}/ufsrv_config.c"
    "${_UFSRV_CONFIG_DPR}/ufsrv_config_generic_callbacks.c"
    "${_UFSRV_CONFIG_DPR}/generated/ufsrv_config_getters_setters_generated.c")
target_include_directories(${EXEC_NAME} PRIVATE
    "${CMAKE_SOURCE_DIR}/src/include/ufsrvcorelib"
    "${_UFSRV_CONFIG_DPR}/generated"
    "${_UFSRV_CONFIG_DPR}")
