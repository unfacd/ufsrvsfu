# cmake-modules/ufsrv_companion.cmake
#
# Companion-library resolution for ufsrvsfu.
#
# The host consumes two companion libraries:
#   uflib        — C utility / data-structure library
#   ufsrvcorelib — ufsrv server domain library (also exports the SFU router
#                  runtime: SfuServerStart/Submit/Stop)
#
# ufsrvrxlib is intentionally absent: no ufsrvsfu translation unit references it
# today. Adding one is a one-line change here and in providers/.
#
# The only provider is system-installed: find_package() against the install
# prefix. There is no vendored packages/<lib> build — this repo has no subtrees.

set(UFSRV_COMPANION_PROVIDER "system-installed" CACHE STRING
    "Companion library resolution provider (system-installed)")
set_property(CACHE UFSRV_COMPANION_PROVIDER PROPERTY STRINGS "system-installed")

if(NOT UFSRV_COMPANION_PROVIDER STREQUAL "system-installed")
    message(FATAL_ERROR
        "ufsrv_companion: unknown UFSRV_COMPANION_PROVIDER='${UFSRV_COMPANION_PROVIDER}'.\n"
        "  Valid value: system-installed")
endif()

if(NOT EXISTS "${CMAKE_CURRENT_LIST_DIR}/providers/${UFSRV_COMPANION_PROVIDER}.cmake")
    message(FATAL_ERROR
        "ufsrv_companion: provider '${UFSRV_COMPANION_PROVIDER}' is not implemented.\n"
        "  Missing: ${CMAKE_CURRENT_LIST_DIR}/providers/${UFSRV_COMPANION_PROVIDER}.cmake")
endif()

if(DEFINED UFSRV_COMPANION_PROVIDER_LOCK AND
   NOT UFSRV_COMPANION_PROVIDER STREQUAL UFSRV_COMPANION_PROVIDER_LOCK)
    message(FATAL_ERROR
        "ufsrv_companion: UFSRV_COMPANION_PROVIDER changed from '${UFSRV_COMPANION_PROVIDER_LOCK}' "
        "to '${UFSRV_COMPANION_PROVIDER}' in an existing build directory.\n"
        "  Configure into a fresh build directory instead.")
endif()
set(UFSRV_COMPANION_PROVIDER_LOCK "${UFSRV_COMPANION_PROVIDER}" CACHE INTERNAL
    "Provider the build directory was configured with")

include("${CMAKE_CURRENT_LIST_DIR}/providers/${UFSRV_COMPANION_PROVIDER}.cmake")

if(_have_companion_libs)
    add_library(ufsrv_companion INTERFACE)
    target_link_libraries(ufsrv_companion INTERFACE
        uflib::uflib
        ufsrvcorelib::ufsrvcorelib)
    add_library(ufsrv::companion ALIAS ufsrv_companion)
endif()
