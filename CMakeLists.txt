# xrlib demos
# Copyright 2024-26 Rune Berg (http://runeberg.io | https://github.com/1runeberg)
# Licensed under Apache 2.0 (https://www.apache.org/licenses/LICENSE-2.0)
# SPDX-License-Identifier: Apache-2.0


cmake_minimum_required(VERSION 3.28 FATAL_ERROR)

set(VISIONOS OFF)
if(CMAKE_SYSTEM_NAME STREQUAL "visionOS")
    set(VISIONOS ON)
else()
    set(CMAKE_SUPPRESS_REGENERATION true)
endif()


######################
# PROJECT DEFINITION #
######################

# Set project variables
project("xrlib_demos" VERSION 1.3.0)

option(STEAMOS_ARM64 "Build demos 01, 02 and 05 for SteamOS ARM64" OFF)

if(STEAMOS_ARM64)
    include(cmake/steamos.cmake)
    return()
endif()

# Set config files
# Set CI files
file(GLOB PROJ_CI
        "${CMAKE_CURRENT_SOURCE_DIR}/.github/workflows/*.yml"
	)
    
file(GLOB PROJ_CONFIG
        "${CMAKE_CURRENT_SOURCE_DIR}/.clang-format"
        "${CMAKE_CURRENT_SOURCE_DIR}/.gitignore"
        "${CMAKE_CURRENT_SOURCE_DIR}/README.md"
        "${CMAKE_CURRENT_SOURCE_DIR}/LICENSE" 
        "${CMAKE_CURRENT_SOURCE_DIR}/CMakeLists.txt" 
        "${CMAKE_CURRENT_SOURCE_DIR}/*.h.in" 
	)

# Organize source folders
set_property(GLOBAL PROPERTY USE_FOLDERS ON)
source_group(CI FILES ${PROJ_CI})
source_group(config FILES ${PROJ_CONFIG})

add_custom_target("_project_config" SOURCES ${PROJ_CI} ${PROJ_CONFIG})    # placeholder target to expose CI and main config files in vs project
set_target_properties("_project_config" PROPERTIES EXCLUDE_FROM_ALL TRUE)  # exclude from builds 

# Set xrlib for all demos
set(XRLIB "xrlib")

# Set project-wide options
option(BUILD_AS_STATIC "Build as static library" OFF)
option(BUILD_SHADERS "Build shaders in resource directory" ON)
option(ENABLE_XRVK "Compile xrvk - pbr render module" ON)
option(ENABLE_RENDERDOC "Enable renderdoc for render debugs" OFF) 
option(ENABLE_VULKAN_DEBUG "Enable vulkan debugging" OFF) 

# Make sure the options propagate to all subdirectories
set(BUILD_AS_STATIC ${BUILD_AS_STATIC} CACHE BOOL "Build as static library" FORCE)
set(BUILD_SHADERS ${BUILD_SHADERS} CACHE BOOL "Build shaders in resource directory" FORCE)
set(ENABLE_XRVK ${ENABLE_XRVK} CACHE BOOL "Compile xrvk - pbr render module" FORCE)
set(ENABLE_RENDERDOC ${ENABLE_RENDERDOC} CACHE BOOL "Enable renderdoc for render debugs" FORCE)
set(ENABLE_VULKAN_DEBUG ${ENABLE_VULKAN_DEBUG} CACHE BOOL "Enable vulkan debugging" FORCE)

# Add xrlib
set(XRLIB_SOURCE "${CMAKE_CURRENT_SOURCE_DIR}/xrlib" CACHE PATH "xrlib source repo")

# Configure OpenXR and MoltenVK before adding xrlib
if(VISIONOS)
    include(cmake/visionos.cmake)
endif()

# We don't need shaders if we're only building checkxr
if(NOT ENABLE_XRVK)
    set(BUILD_SHADERS OFF)
endif()

add_subdirectory("${XRLIB_SOURCE}" "${CMAKE_CURRENT_BINARY_DIR}/xrlib")

set(XRLIB_ROOT "${XRLIB_SOURCE}")
set(XRLIB_INCLUDE "${XRLIB_ROOT}/include")
set(XRLIB_RES "${XRLIB_ROOT}/res")
if(NOT DEFINED XRLIB_BIN_OUT)
    set(XRLIB_BIN_OUT "${XRLIB_ROOT}/bin")
endif()
if(NOT DEFINED XRLIB_LIB_OUT)
    set(XRLIB_LIB_OUT "${XRLIB_ROOT}/lib")
endif()
set(XRLIB_THIRD_PARTY "${XRLIB_ROOT}/third_party")

set(XRVK_SHADERS_BIN "${XRLIB_ROOT}/res/shaders/bin")
set(XRVK_MODELS_BIN "${XRLIB_ROOT}/res/models/bin")

set(OPENXR_ROOT "${XRLIB_THIRD_PARTY}/openxr")
set(OPENXR_INCLUDE "${OPENXR_ROOT}/include")


###############
# BUILD DEMOS #
###############

include(cmake/demo_features.cmake)

# List of demos
set(DEMOS
    demo-01_checkxr
    demo-02_displayxr
    demo-03_passthroughxr
    demo-04_handtrackingxr
    demo-05_inputxr
    demo-06_gltfxr
)

if(ANDROID)

    # Only build the current Android project defined in build.gradle (cmakeArgs)
    if(NOT ANDROID_PROJECT IN_LIST DEMOS)
        message(FATAL_ERROR "Set ANDROID_PROJECT to one of ${DEMOS}")
    endif()

    set(DEMOS "${ANDROID_PROJECT}")
    message("Android project to build: ${ANDROID_PROJECT}")
elseif(VISIONOS)
    set(VISIONOS_PROJECT "" CACHE STRING "Demo to build for visionOS")

    if(NOT VISIONOS_PROJECT MATCHES "^demo-[0-9]+_[a-zA-Z0-9_]+$" OR
       NOT EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/${VISIONOS_PROJECT}/visionos/CMakeLists.txt")
        message(FATAL_ERROR "Set VISIONOS_PROJECT to a demo with visionOS CMake support, such as demo-02_displayxr")
    endif()

    add_subdirectory("${VISIONOS_PROJECT}")
    message(STATUS "visionOS project to build: ${VISIONOS_PROJECT}")
    return()
endif()

# Add the demos we can build with the selected xrlib options
foreach(DEMO IN LISTS DEMOS)
    if(NOT ENABLE_XRVK AND NOT DEMO STREQUAL "demo-01_checkxr")
        set(REQUIRES "ENABLE_XRVK=ON")
    elseif(EXCLUDE_EXT_HAND_TRACKING AND DEMO STREQUAL "demo-04_handtrackingxr")
        set(REQUIRES "EXCLUDE_EXT_HAND_TRACKING=OFF")
    elseif(EXCLUDE_FB_PASSTHROUGH AND (DEMO STREQUAL "demo-03_passthroughxr" OR
           (ANDROID AND DEMO STREQUAL "demo-06_gltfxr")))
        set(REQUIRES "EXCLUDE_FB_PASSTHROUGH=OFF and EXCLUDE_FB_TRIANGLE_MESH=OFF")
    else()
        add_subdirectory("${DEMO}")
        continue()
    endif()

    if(ANDROID)
        message(FATAL_ERROR "${DEMO} requires ${REQUIRES}")
    endif()

    message(STATUS "Skipping ${DEMO} (requires ${REQUIRES})")
endforeach()

# Set startup app
if(MSVC)
    if(TARGET inputxr)
        set(STARTUP_APP inputxr)
    else()
        set(STARTUP_APP checkxr)
    endif()

    set_property(DIRECTORY PROPERTY VS_STARTUP_PROJECT ${STARTUP_APP})
    message("Startup project for VS set to: ${STARTUP_APP}")
endif()


###############
# BUILD TESTS #
###############

# Build tests by default when building the demos on their own with xrvk
include(CMakeDependentOption)
cmake_dependent_option(XRLIB_DEMOS_BUILD_TESTS "Build demo tests" ${PROJECT_IS_TOP_LEVEL} "ENABLE_XRVK AND NOT CMAKE_CROSSCOMPILING AND NOT ANDROID" OFF)

# If we turn tests off, update the CMake options and clear the previous tests from CTest
if(XRLIB_DEMOS_BUILD_TESTS OR EXISTS "${CMAKE_CURRENT_BINARY_DIR}/tests/CTestTestfile.cmake")
    enable_testing()
    add_subdirectory(tests)
endif()
