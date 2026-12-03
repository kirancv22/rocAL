# One CTest test per GTest *suite* (not per case), so `ctest -L rocal` lists readable units
# and a GPU fault takes down a single suite rather than the whole binary.
#
# gtest_discover_tests() already registers one CTest entry per test case at build time by
# querying the binary. We keep that (it is the mechanism the plan calls for) and additionally
# label everything so `ctest -L` works. The TEST_PREFIX keeps rocAL's entries from colliding
# with any other project's when the suites are installed and run together.

include(GoogleTest)

# rocal_discover_tests(<target>)
# Wraps gtest_discover_tests with the project's conventions: a stable prefix, a label for
# tier/selection globs, and a per-case timeout so a hang is a failure, not a stuck CI job.
function(rocal_discover_tests target)
    # Point the discovered tests at the build-time-generated skip list (ROCAL_SKIP_LIST_TXT,
    # set in the top-level CMakeLists). When it is unset (e.g. no python at configure time),
    # the tests simply run with no skips, and ROCAL_TEST_SKIP_LIST can still be set by hand.
    if(ROCAL_SKIP_LIST_TXT)
        gtest_discover_tests(${target}
            TEST_PREFIX "rocal."
            PROPERTIES
                LABELS "rocal"
                TIMEOUT 300
                ENVIRONMENT "ROCAL_TEST_SKIP_LIST=${ROCAL_SKIP_LIST_TXT}"
            DISCOVERY_TIMEOUT 60
            DISCOVERY_MODE PRE_TEST
        )
    else()
        gtest_discover_tests(${target}
            TEST_PREFIX "rocal."
            PROPERTIES
                LABELS "rocal"
                TIMEOUT 300
            DISCOVERY_TIMEOUT 60
            DISCOVERY_MODE PRE_TEST
        )
    endif()
endfunction()
