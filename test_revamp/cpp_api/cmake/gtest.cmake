# GoogleTest acquisition for the rocAL C++ test suite.
#
# Policy (matches rocm-libraries' shared_third_party.cmake): prefer a system GTest, and fall
# back to a pinned FetchContent build. The pin is by URL + URL_HASH so a tag being re-pointed
# upstream cannot silently change what we build. v1.17.0 matches the monorepo pin.

find_package(GTest 1.12 QUIET)

if(GTest_FOUND)
    message(STATUS "rocAL tests: using system GTest ${GTest_VERSION}")
else()
    message(STATUS "rocAL tests: system GTest not found, fetching v1.17.0")
    include(FetchContent)
    FetchContent_Declare(
        googletest
        URL      https://github.com/google/googletest/archive/refs/tags/v1.17.0.tar.gz
        URL_HASH SHA256=65fab701d9829d38cb77c14acdc431d2108bfdbf8979e40eb8ae567edf10b27c
    )
    # Do not install fetched GTest alongside rocAL, and keep Windows CRT consistent.
    set(INSTALL_GTEST OFF CACHE BOOL "" FORCE)
    set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
    FetchContent_MakeAvailable(googletest)
endif()

# Normalise to GTest::-namespaced targets. A system package already exports them; the
# FetchContent build exports plain gtest / gtest_main, so alias those when the namespaced
# forms are absent.
if(NOT TARGET GTest::gtest)
    add_library(GTest::gtest ALIAS gtest)
endif()
if(NOT TARGET GTest::gtest_main)
    add_library(GTest::gtest_main ALIAS gtest_main)
endif()
