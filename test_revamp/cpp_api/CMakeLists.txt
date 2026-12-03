################################################################################
# MIT License
# Copyright (c) 2025 Advanced Micro Devices, Inc.
################################################################################
#
# rocAL C++ GTest suite (Phase 1).
#
# This is a standalone CMake project, like the other tests/cpp_api sub-projects: it builds
# against the *installed* rocAL + RPP at ROCM_PATH, and it installs its own binary so QA and
# TheRock can run the suite without a source checkout.
#
# Targets:
#   rocal_framework_selftest  - pure-CPU checks of the test framework itself (tensor
#                               comparator, parameter grid, case-name formatter, tolerance).
#                               No rocAL / RPP dependency, so it always builds.
#   rocal_cpp_tests           - the op suites. Built only when rocAL and RPP are found; each
#                               op is compared in-process against its rppt_* oracle.
#
cmake_minimum_required(VERSION 3.14)

# ---- ROCm path (same resolution order as tests/cpp_api/*) --------------------------------
if(DEFINED ENV{ROCM_PATH})
    set(ROCM_PATH $ENV{ROCM_PATH} CACHE PATH "Default ROCm installation path")
elseif(NOT DEFINED ROCM_PATH)
    set(ROCM_PATH /opt/rocm CACHE PATH "Default ROCm installation path")
endif()

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
if(NOT DEFINED CMAKE_CXX_COMPILER AND EXISTS "${ROCM_PATH}/lib/llvm/bin/amdclang++")
    set(CMAKE_C_COMPILER   ${ROCM_PATH}/lib/llvm/bin/amdclang)
    set(CMAKE_CXX_COMPILER ${ROCM_PATH}/lib/llvm/bin/amdclang++)
endif()

project(rocal_cpp_tests LANGUAGES CXX)

list(APPEND CMAKE_MODULE_PATH ${CMAKE_CURRENT_SOURCE_DIR}/cmake)

# BUILD_TESTING gate (the monorepo convention). When OFF, this project is a no-op.
include(CTest)
include(GNUInstallDirs)
if(NOT BUILD_TESTING)
    message(STATUS "rocAL tests: BUILD_TESTING is OFF, nothing to build")
    return()
endif()

enable_testing()
include(${CMAKE_CURRENT_SOURCE_DIR}/cmake/gtest.cmake)
include(${CMAKE_CURRENT_SOURCE_DIR}/cmake/grouped_tests.cmake)
# RPP reference models for the attribution arm (defines the rpp::test_reference INTERFACE target).
include(${CMAKE_CURRENT_SOURCE_DIR}/cmake/rpp_reference.cmake)

# ---- Skip list: generated at build time, never committed --------------------------------
# ../common/skip_list.py is the single source of truth (shared with the Phase 0 comparator).
# The C++ suite can't import a Python module, so a flat skip_list.txt is generated from it into
# the build tree (not the source tree -> nothing to commit) and handed to the discovered tests
# via ROCAL_TEST_SKIP_LIST (see cmake/grouped_tests.cmake).
find_program(PYTHON3_EXECUTABLE NAMES python3 python)
if(PYTHON3_EXECUTABLE)
    set(ROCAL_SKIP_LIST_TXT ${CMAKE_CURRENT_BINARY_DIR}/skip_list.txt)
    add_custom_command(
        OUTPUT ${ROCAL_SKIP_LIST_TXT}
        COMMAND ${PYTHON3_EXECUTABLE}
                ${CMAKE_CURRENT_SOURCE_DIR}/../common/generate_skip_list.py
                --out ${ROCAL_SKIP_LIST_TXT}
        DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/../common/skip_list.py
                ${CMAKE_CURRENT_SOURCE_DIR}/../common/generate_skip_list.py
        COMMENT "Generating skip_list.txt from common/skip_list.py")
    add_custom_target(rocal_skip_list ALL DEPENDS ${ROCAL_SKIP_LIST_TXT})
else()
    message(WARNING "rocAL tests: python not found; skip_list.txt will not be generated "
                    "(tests run with no skips unless ROCAL_TEST_SKIP_LIST is set by hand).")
endif()

set(FRAMEWORK_DIR ${CMAKE_CURRENT_SOURCE_DIR}/src/framework)

# ---- Target 1: framework self-test (pure CPU, no rocAL / RPP) ----------------------------
add_executable(rocal_framework_selftest
    ${CMAKE_CURRENT_SOURCE_DIR}/selftest/framework_selftest.cpp
    ${FRAMEWORK_DIR}/host_tensor.cpp
    ${FRAMEWORK_DIR}/grid.cpp
    ${FRAMEWORK_DIR}/tolerance.cpp
    ${FRAMEWORK_DIR}/skip_list.cpp
)
target_include_directories(rocal_framework_selftest PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)
target_link_libraries(rocal_framework_selftest PRIVATE GTest::gtest GTest::gtest_main)
# The framework's own sources are held warning-clean (RPP #11802 convention).
target_compile_options(rocal_framework_selftest PRIVATE -Wall -Wextra -Werror)
rocal_discover_tests(rocal_framework_selftest)
if(TARGET rocal_skip_list)
    add_dependencies(rocal_framework_selftest rocal_skip_list)
endif()

# ---- Target 2: op suites (need installed rocAL + RPP) ------------------------------------
find_library(ROCAL_LIBRARY NAMES rocal HINTS ${ROCM_PATH}/lib)
find_path(ROCAL_INCLUDE_DIR NAMES rocal_api.h PATHS ${ROCM_PATH}/include/rocal)
find_library(RPP_LIBRARY NAMES rpp HINTS ${ROCM_PATH}/lib)
find_path(RPP_INCLUDE_DIR NAMES rppt.h PATHS ${ROCM_PATH}/include/rpp)

if(NOT (ROCAL_LIBRARY AND ROCAL_INCLUDE_DIR AND RPP_LIBRARY AND RPP_INCLUDE_DIR))
    message(WARNING
        "rocAL tests: rocAL and/or RPP not found under ROCM_PATH='${ROCM_PATH}'. "
        "Building the framework self-test only; the op suites are skipped. "
        "Install rocAL + RPP (or point ROCM_PATH at them) to build rocal_cpp_tests.")
    return()
endif()

# Backend detection, mirroring tests/cpp_api/CMakeLists.txt: HIP when RPP was built with it.
set(RPP_BACKEND_HIP 0)
if(EXISTS ${RPP_INCLUDE_DIR}/rpp_backend.h)
    file(READ ${RPP_INCLUDE_DIR}/rpp_backend.h _rpp_backend_file)
    string(REGEX MATCH "RPP_BACKEND_HIP ([0-9]*)" _ ${_rpp_backend_file})
    set(RPP_BACKEND_HIP ${CMAKE_MATCH_1})
endif()

file(GLOB_RECURSE OP_TEST_SOURCES ${CMAKE_CURRENT_SOURCE_DIR}/src/tests/*.cpp)

add_executable(rocal_cpp_tests
    ${CMAKE_CURRENT_SOURCE_DIR}/src/main.cpp
    ${FRAMEWORK_DIR}/host_tensor.cpp
    ${FRAMEWORK_DIR}/grid.cpp
    ${FRAMEWORK_DIR}/tolerance.cpp
    ${FRAMEWORK_DIR}/rocal_pipeline.cpp
    ${FRAMEWORK_DIR}/rpp_oracle.cpp
    ${FRAMEWORK_DIR}/skip_list.cpp
    ${OP_TEST_SOURCES}
)
target_include_directories(rocal_cpp_tests PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)
# rocAL / RPP / ROCm headers are SYSTEM includes so their warnings do not trip the suite's
# -Werror; only the suite's own sources are held warning-clean.
target_include_directories(rocal_cpp_tests SYSTEM PRIVATE
    ${ROCAL_INCLUDE_DIR}
    ${ROCM_PATH}/include/rocal
    ${RPP_INCLUDE_DIR}
    ${ROCM_PATH}/include
)
target_compile_options(rocal_cpp_tests PRIVATE -Wall -Wextra -Werror)
# librocal carries Python C-API symbols (PythonFunction operator); link libpython to resolve
# them, mirroring tests/cpp_api/unit_tests.
find_package(Python3 QUIET COMPONENTS Development.Embed)

# main.cpp supplies main(), so link gtest (not gtest_main).
target_link_libraries(rocal_cpp_tests PRIVATE
    ${ROCAL_LIBRARY} ${RPP_LIBRARY} GTest::gtest
    $<TARGET_NAME_IF_EXISTS:Python3::Python>)

if(RPP_BACKEND_HIP)
    # The installed RPP headers are built HIP-side: rppdefs.h uses __host__/__device__
    # (RPP_HOST_DEVICE). Pulling in the HIP runtime headers defines those for host
    # compilation, exactly as tests/cpp_api/unit_tests does. amdclang++ is already the
    # compiler (resolved from ROCM_PATH above).
    find_package(HIP QUIET)
    if(HIP_FOUND)
        target_include_directories(rocal_cpp_tests SYSTEM PRIVATE
            ${HIP_INCLUDE_DIRS} ${HIP_INCLUDE_DIRS}/hip)
        target_link_libraries(rocal_cpp_tests PRIVATE ${HIP_LIBRARIES})
    else()
        target_include_directories(rocal_cpp_tests SYSTEM PRIVATE ${ROCM_PATH}/include)
    endif()
    target_compile_definitions(rocal_cpp_tests PRIVATE ROCAL_TEST_BACKEND_HIP=1 ENABLE_HIP=1)
    message(STATUS "rocAL tests: backend = HIP")
else()
    target_compile_definitions(rocal_cpp_tests PRIVATE ROCAL_TEST_BACKEND_HIP=0)
    message(STATUS "rocAL tests: backend = CPU")
endif()

# Install the binary so it is runnable without a source checkout (COMPONENT test), with an
# RPATH that finds the co-installed rocAL / RPP from bin/.
install(TARGETS rocal_cpp_tests
        RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
        COMPONENT test)
set_target_properties(rocal_cpp_tests PROPERTIES
    INSTALL_RPATH "$ORIGIN/../lib")

rocal_discover_tests(rocal_cpp_tests)
if(TARGET rocal_skip_list)
    add_dependencies(rocal_cpp_tests rocal_skip_list)
endif()

# Convenience target: generate the deterministic JPEG fixtures the op suites decode. The
# suites read ROCAL_TEST_FIXTURES (never ROCAL_DATA_PATH); point it at this directory.
#   cmake --build . --target rocal_generate_fixtures
#   ROCAL_TEST_FIXTURES=<build>/rocal_test_fixtures/images ctest -L rocal
set(ROCAL_FIXTURE_DIR ${CMAKE_CURRENT_BINARY_DIR}/rocal_test_fixtures/images)
find_program(PYTHON3_EXECUTABLE NAMES python3 python)
if(PYTHON3_EXECUTABLE)
    add_custom_target(rocal_generate_fixtures
        COMMAND ${PYTHON3_EXECUTABLE}
                ${CMAKE_CURRENT_SOURCE_DIR}/../fixtures/generate_fixtures.py
                --out ${ROCAL_FIXTURE_DIR}
        COMMENT "Generating deterministic JPEG fixtures in ${ROCAL_FIXTURE_DIR}")
endif()
