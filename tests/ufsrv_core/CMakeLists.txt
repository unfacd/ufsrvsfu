# ufsrv_core subsystem tests

# Version accessor tests — exercise the app version.c generation pipeline.
# Generate version.c for the test at configure time (the main target uses a
# custom target, so the file may not exist yet when tests configure).
execute_process(
    COMMAND bash ${PROJECT_SOURCE_DIR}/src/version.c.sh
    WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}
)
add_c_test(
    NAME ufsrv_core_version_tests
    TEST_SOURCE version_tests.cpp
    C_SOURCES ${CMAKE_CURRENT_BINARY_DIR}/version.c
    INCLUDE_DIRS ${PROJECT_SOURCE_DIR}/src/include
)
