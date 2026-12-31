# xrlib demo tests
# Copyright 2026-27 Rune Berg (http://runeberg.io | https://github.com/1runeberg)
# Licensed under Apache 2.0 (https://www.apache.org/licenses/LICENSE-2.0)
# SPDX-License-Identifier: Apache-2.0


###################
# TEST DEFINITION #
###################

# Set test options for the demos
cmake_dependent_option(XRLIB_DEMOS_TEST_LOGIC "Test demo input and scene updates" ON "XRLIB_DEMOS_BUILD_TESTS" OFF)
cmake_dependent_option(XRLIB_DEMOS_TEST_ASSETS "Test the bundled models, textures and lighting" ON "XRLIB_DEMOS_BUILD_TESTS" OFF)

# No tests to build, so we don't need Catch2
if(NOT XRLIB_DEMOS_TEST_LOGIC AND NOT XRLIB_DEMOS_TEST_ASSETS)
    return()
endif()

# Check the library sources as well as the demos that use them
get_target_property(XRLIB_SOURCES xrlib SOURCES)
foreach(EXTENSION IN ITEMS EXT/hand_tracking FB/triangle_mesh FB/passthrough)
    string(TOUPPER "${EXTENSION}" OPTION_NAME)
    string(REPLACE "/" "_" OPTION_NAME "${OPTION_NAME}")

    if(EXCLUDE_${OPTION_NAME} AND "${XRLIB_ROOT}/src/ext/${EXTENSION}.cpp" IN_LIST XRLIB_SOURCES)
        message(FATAL_ERROR "xrlib still builds ${EXTENSION} with EXCLUDE_${OPTION_NAME}=ON")
    endif()
endforeach()


######################################
# SET PROJECT TECHNICAL REQUIREMENTS #
######################################

# C++ standard for this project
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)


##################################
# BUILD THIRD PARTY DEPENDENCIES #
##################################

# Add Catch2 if the parent project hasn't already included it
if(NOT TARGET Catch2::Catch2WithMain)
    if(EXISTS "${XRLIB_THIRD_PARTY}/catch2/CMakeLists.txt")
        add_subdirectory("${XRLIB_THIRD_PARTY}/catch2" catch2 EXCLUDE_FROM_ALL)
    else()

        # If xrlib doesn't include Catch2, check for a local install before downloading it
        include(FetchContent)
        FetchContent_Declare(Catch2
            GIT_REPOSITORY https://github.com/catchorg/Catch2.git
            GIT_TAG 08092139210881f01a34e60c5f2fd6afa0ea4024
            EXCLUDE_FROM_ALL
            FIND_PACKAGE_ARGS 3.16.1 CONFIG
        )
        FetchContent_MakeAvailable(Catch2)
    endif()
endif()

if(EXISTS "${XRLIB_THIRD_PARTY}/catch2/extras/Catch.cmake")
    list(APPEND CMAKE_MODULE_PATH "${XRLIB_THIRD_PARTY}/catch2/extras")
endif()

include(Catch)

if(APPLE)
    find_package(Vulkan REQUIRED)
endif()


#######################
# BUILD TEST BINARIES #
#######################

# Create a separate executable for each set of tests
function(add_demo_tests target)
    add_executable(${target} ${ARGN})
    target_include_directories(${target} PRIVATE "${PROJECT_SOURCE_DIR}" "${PROJECT_SOURCE_DIR}/xrapp")
    target_link_libraries(${target} PRIVATE xrlib Catch2::Catch2WithMain)

    # For macOS, add the path to the Vulkan loader so we can run the tests from the build directory
    if(APPLE)
        set_property(TARGET ${target} APPEND PROPERTY BUILD_RPATH "$<TARGET_FILE_DIR:Vulkan::Vulkan>")
    endif()

    # Run the tests from the repo root so we can load each demo's assets
    catch_discover_tests(${target}
        TEST_PREFIX "${target}."
        DISCOVERY_MODE PRE_TEST
        WORKING_DIRECTORY "${PROJECT_SOURCE_DIR}"
        DL_PATHS "$<TARGET_FILE_DIR:xrlib>"
        ADD_TAGS_AS_LABELS
    )
endfunction()

# Only add tests for extensions we're building with xrlib
if(XRLIB_DEMOS_TEST_LOGIC)
    add_demo_tests(demo-logic-tests inputxr.cpp gltfxr.cpp ../demo-05_inputxr/src/controls.cpp)

    if(NOT EXCLUDE_EXT_HAND_TRACKING)
        target_sources(demo-logic-tests PRIVATE handtrackingxr.cpp)
    endif()

    if(NOT EXCLUDE_FB_PASSTHROUGH)
        target_sources(demo-logic-tests PRIVATE passthroughxr.cpp)
    endif()
endif()

# Check the models, textures and lighting used by inputxr and gltfxr
if(XRLIB_DEMOS_TEST_ASSETS)
    add_demo_tests(demo-asset-tests assets.cpp)
    target_link_libraries(demo-asset-tests PRIVATE fastgltf::fastgltf simdjson)
endif()
