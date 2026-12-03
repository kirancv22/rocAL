# RPP reference-model sourcing for the attribution arm (the independent `R` reference).
#
# A single indirection decides where the reference headers come from, so migration (rocAL into
# the monorepo) is a one-line repoint and nothing in the test sources changes:
#
#   ROCAL_RPP_REFERENCE_DIR   directory that contains  reference/<op>_ref.hpp  and  framework/*.hpp
#                             (mirrors upstream projects/rpp/utilities/test/src)
#
# Three ways to set it, in precedence order:
#   1. -DROCAL_RPP_REFERENCE_DIR=/path/to/src        (in-tree sibling after migration, or a checkout)
#   2. -DROCAL_RPP_REFERENCE_FETCH=ON                (sparse FetchContent of reference/+framework/ at the pin)
#   3. (default) the vendored, offline copy under third_party/rpp_reference
#
# Whatever the source, this module defines the INTERFACE target `rpp::test_reference` carrying the
# include dir, so op suites just `target_link_libraries(... rpp::test_reference)` and
# `#include "reference/<op>_ref.hpp"`.

# The upstream commit the vendored copy was taken from; also compiled into the version banner so a
# failing run names the reference it ran against. Keep in sync with third_party/rpp_reference/REFRESH.md.
set(ROCAL_RPP_REFERENCE_SHA "fd08f760565255fe19714004c44c36f2677aab5f"
    CACHE STRING "Pinned ROCm/rocm-libraries commit the RPP reference models come from")

option(ROCAL_RPP_REFERENCE_FETCH "Fetch the RPP reference headers from upstream instead of using the vendored copy" OFF)

set(_rocal_vendored_ref_dir ${CMAKE_CURRENT_SOURCE_DIR}/third_party/rpp_reference)

if(ROCAL_RPP_REFERENCE_DIR)
    # (1) explicit path wins (migration / local checkout).
    message(STATUS "rocAL tests: RPP reference from ROCAL_RPP_REFERENCE_DIR='${ROCAL_RPP_REFERENCE_DIR}'")
elseif(ROCAL_RPP_REFERENCE_FETCH)
    # (2) networked sparse checkout of just the reference + framework dirs at the pin.
    include(FetchContent)
    FetchContent_Declare(
        rpp_reference_src
        GIT_REPOSITORY https://github.com/ROCm/rocm-libraries.git
        GIT_TAG        ${ROCAL_RPP_REFERENCE_SHA}
        GIT_SHALLOW    FALSE
        SOURCE_SUBDIR  projects/rpp/utilities/test/src   # no CMake there; just populate
    )
    FetchContent_Populate(rpp_reference_src)
    set(ROCAL_RPP_REFERENCE_DIR ${rpp_reference_src_SOURCE_DIR}/projects/rpp/utilities/test/src)
    message(STATUS "rocAL tests: RPP reference fetched at ${ROCAL_RPP_REFERENCE_SHA}")
else()
    # (3) default: vendored, offline.
    set(ROCAL_RPP_REFERENCE_DIR ${_rocal_vendored_ref_dir})
    message(STATUS "rocAL tests: RPP reference from vendored copy (pin ${ROCAL_RPP_REFERENCE_SHA})")
endif()

if(NOT EXISTS ${ROCAL_RPP_REFERENCE_DIR}/reference)
    message(WARNING
        "rocAL tests: ROCAL_RPP_REFERENCE_DIR='${ROCAL_RPP_REFERENCE_DIR}' has no reference/ "
        "subdirectory; the attribution arm will not build. Expected a mirror of "
        "projects/rpp/utilities/test/src.")
endif()

add_library(rpp_test_reference INTERFACE)
add_library(rpp::test_reference ALIAS rpp_test_reference)
target_include_directories(rpp_test_reference SYSTEM INTERFACE ${ROCAL_RPP_REFERENCE_DIR})
target_compile_definitions(rpp_test_reference INTERFACE
    ROCAL_RPP_REFERENCE_SHA="${ROCAL_RPP_REFERENCE_SHA}")
