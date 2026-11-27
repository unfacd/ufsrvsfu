# Master test CMakeLists.txt for ufsrvsfu
# Fetched googletest is available via GTest::gtest and GTest::gtest_main targets

# Compile definitions matching the production build
add_compile_definitions(HAVE_CONFIG_UFSRVSFU_H HAVE_CONFIG_UFSRVCORELIB_H)

# Shared main() for all test executables — avoids recompiling it per test
add_library(gtest_shared_main OBJECT main.cpp)
target_link_libraries(gtest_shared_main PUBLIC GTest::gtest GTest::gtest_main)
ufsrv_apply_build_options(gtest_shared_main)

# — Helper to add a C++ test executable ——————————————————————————
#
# add_c_test(
#     NAME <name>
#     TEST_SOURCE <file.cpp>
#     [C_SOURCES <file.c> ...]
#     [INCLUDE_DIRS <dir> ...]
#     [LIBRARIES <lib> ...]
# )
#
# Sets LINKER_LANGUAGE to CXX (needed when C sources are compiled in)
# and links -fprofile-arcs (needed because C sources inherit coverage flags).
function(add_c_test)
    set(options "")
    set(oneValueArgs NAME TEST_SOURCE)
    set(multiValueArgs C_SOURCES INCLUDE_DIRS LIBRARIES)
    cmake_parse_arguments(TEST "${options}" "${oneValueArgs}" "${multiValueArgs}" ${ARGN})

    add_executable(${TEST_NAME}
        ${TEST_TEST_SOURCE}
        $<TARGET_OBJECTS:gtest_shared_main>
        ${TEST_C_SOURCES}
    )
    set_target_properties(${TEST_NAME} PROPERTIES LINKER_LANGUAGE CXX)
    target_include_directories(${TEST_NAME} PRIVATE ${TEST_INCLUDE_DIRS})
    target_link_libraries(${TEST_NAME} PRIVATE GTest::gtest GTest::gtest_main stdc++ m ${TEST_LIBRARIES})
    ufsrv_apply_build_options(${TEST_NAME})
    add_test(NAME ${TEST_NAME} COMMAND ${TEST_NAME})
endfunction()

# Per-subsystem test targets
add_subdirectory(ufsrv_core)
