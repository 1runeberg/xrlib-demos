# Copyright 2026-27 Rune Berg (http://runeberg.io | https://github.com/1runeberg)
# Licensed under Apache 2.0 (https://www.apache.org/licenses/LICENSE-2.0)
# SPDX-License-Identifier: Apache-2.0

set(STEAMOS_PROJECT "" CACHE STRING "Demo to build for SteamOS ARM64")
set(STEAMOS_DEMOS demo-01_checkxr demo-02_displayxr demo-05_inputxr)

if(NOT STEAMOS_PROJECT IN_LIST STEAMOS_DEMOS)
    message(FATAL_ERROR "Set STEAMOS_PROJECT to demo-01_checkxr, demo-02_displayxr or demo-05_inputxr")
endif()

add_subdirectory("${STEAMOS_PROJECT}")

# Run the demo tests with the selected SteamOS build
include(CMakeDependentOption)
cmake_dependent_option(XRLIB_DEMOS_BUILD_TESTS "Build demo tests" OFF "ENABLE_XRVK AND NOT CMAKE_CROSSCOMPILING" OFF)

if(XRLIB_DEMOS_BUILD_TESTS OR EXISTS "${CMAKE_CURRENT_BINARY_DIR}/tests/CTestTestfile.cmake")
    get_target_property(XRLIB_ROOT xrlib SOURCE_DIR)
    set(XRLIB_THIRD_PARTY "${XRLIB_ROOT}/third_party")
    include("${CMAKE_CURRENT_LIST_DIR}/demo_features.cmake")

    enable_testing()
    add_subdirectory(tests)
endif()
