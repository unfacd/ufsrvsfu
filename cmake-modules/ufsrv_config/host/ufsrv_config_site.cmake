#
# cmake-modules/ufsrv_config/host/ufsrv_config_site.cmake
#
# Site declaration for the ufsrvsfu config composition.
#

if(NOT DEFINED UFSRV_CONFIG_HOST_LIBRARIES)
    set(UFSRV_CONFIG_HOST_LIBRARIES "ufsrvcorelib;ufsrvsfu")
endif()

get_filename_component(_site_sibling_root "${UFSRV_CONFIG_SOURCE_DIR}/.." ABSOLUTE)

if(NOT DEFINED UFSRV_CONFIG_HOST_SOURCE_ufsrvcorelib)
    set(UFSRV_CONFIG_HOST_SOURCE_ufsrvcorelib "local:${_site_sibling_root}/ufsrvcorelib")
endif()
if(NOT DEFINED UFSRV_CONFIG_HOST_SOURCE_ufsrvsfu)
    set(UFSRV_CONFIG_HOST_SOURCE_ufsrvsfu "local:${UFSRV_CONFIG_SOURCE_DIR}")
endif()

if(NOT DEFINED UFSRV_CONFIG_HOST_CANONICAL_SUB)
    set(UFSRV_CONFIG_HOST_CANONICAL_SUB "${_site_sibling_root}/ufsrvcorelib")
endif()

if(NOT DEFINED UFSRV_CONFIG_COMPOSER_ufsrvsfu_CATALOGUE)
    set(UFSRV_CONFIG_COMPOSER_ufsrvsfu_CATALOGUE
        "dev/scripts/ufsrv_config_generator/ufsrvsfu/ufsrv_config_generator_fields.c.input")
endif()

if(NOT DEFINED UFSRV_CONFIG_COMPOSER_ufsrvsfu_INCLUDE_PREFIX)
    set(UFSRV_CONFIG_COMPOSER_ufsrvsfu_INCLUDE_PREFIX "ufsrvcorelib")
endif()
