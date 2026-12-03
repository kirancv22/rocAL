// Copyright (c) 2025 Advanced Micro Devices, Inc.
//
// Bridges the Phase 0 skip list (test_revamp/common/skip_list.txt)
// into the GTest harness so a single ticketed list governs both the pixel-comparison driver
// and the C++ suites. Same policy as Phase 0: a skipped case is reported SKIPPED (never
// passed), every entry carries a ticket, and ROCAL_RUN_SKIPPED=1 ignores the list so a fixed
// case fails loudly instead of staying hidden.
//
// Pure CPU (no gtest/rocAL/RPP) so the self-test can exercise the matching logic.
#ifndef ROCAL_TEST_FRAMEWORK_SKIP_LIST_H
#define ROCAL_TEST_FRAMEWORK_SKIP_LIST_H

#include <string>
#include <vector>

namespace rocal_test {

// Resolve the skip-list file: ROCAL_TEST_SKIP_LIST if set, else empty (no skips). The path is
// not hardcoded to the source tree so the installed binary can point at any ticketed list.
std::string SkipListPath();

// Parse a skip-list file (one case-name prefix per line, '#' comments). Missing file -> {}.
std::vector<std::string> LoadSkipList(const std::string& path);

// True if ROCAL_RUN_SKIPPED is set to "1": ignore the list and run everything.
bool RunSkippedRequested();

// True if case_name matches any entry (equals it or starts with it), unless RunSkippedRequested.
// 'entries' is typically LoadSkipList(SkipListPath()); passing it in keeps this testable.
bool IsSkipped(const std::string& case_name, const std::vector<std::string>& entries);

// Convenience: load the default list once and test case_name against it. Returns the matching
// entry (so the caller can print it) or an empty string if not skipped.
std::string SkipReason(const std::string& case_name);

}  // namespace rocal_test

#endif  // ROCAL_TEST_FRAMEWORK_SKIP_LIST_H
