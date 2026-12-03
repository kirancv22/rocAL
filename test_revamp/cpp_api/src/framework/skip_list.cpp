// Copyright (c) 2025 Advanced Micro Devices, Inc.
#include "framework/skip_list.h"

#include <fnmatch.h>

#include <cstdlib>
#include <fstream>

namespace rocal_test {

namespace {

std::string Trim(const std::string& s) {
    const char* ws = " \t\r\n";
    const auto b = s.find_first_not_of(ws);
    if (b == std::string::npos) return "";
    const auto e = s.find_last_not_of(ws);
    return s.substr(b, e - b + 1);
}

// A skip entry is a GTest-style filter glob ('*' and '?') matched against the full case
// name (the same convention as RPP's framework/skip_list.hpp). A bare token with no glob
// metacharacter keeps prefix semantics for back-compat.
bool MatchOne(const std::string& case_name, const std::string& entry) {
    if (entry.find_first_of("*?[") != std::string::npos) {
        return fnmatch(entry.c_str(), case_name.c_str(), 0) == 0;
    }
    return case_name.compare(0, entry.size(), entry) == 0;
}

}  // namespace

std::string SkipListPath() {
    const char* p = std::getenv("ROCAL_TEST_SKIP_LIST");
    return p ? std::string(p) : std::string();
}

std::vector<std::string> LoadSkipList(const std::string& path) {
    std::vector<std::string> entries;
    if (path.empty()) return entries;
    std::ifstream in(path);
    if (!in) return entries;
    std::string line;
    while (std::getline(in, line)) {
        const auto hash = line.find('#');
        if (hash != std::string::npos) line = line.substr(0, hash);
        line = Trim(line);
        if (!line.empty()) entries.push_back(line);
    }
    return entries;
}

bool RunSkippedRequested() {
    // One switch governs both suites. ROCAL_TEST_NO_SKIP_LIST is the canonical name (shared
    // with the Phase 0 Python comparator, skip_list.py); ROCAL_RUN_SKIPPED is kept as a
    // back-compat alias.
    for (const char* name : {"ROCAL_TEST_NO_SKIP_LIST", "ROCAL_RUN_SKIPPED"}) {
        const char* v = std::getenv(name);
        if (v != nullptr && std::string(v) == "1") return true;
    }
    return false;
}

bool IsSkipped(const std::string& case_name, const std::vector<std::string>& entries) {
    if (RunSkippedRequested()) return false;
    for (const auto& e : entries) {
        if (MatchOne(case_name, e)) return true;
    }
    return false;
}

std::string SkipReason(const std::string& case_name) {
    if (RunSkippedRequested()) return "";
    const auto entries = LoadSkipList(SkipListPath());
    for (const auto& e : entries) {
        if (MatchOne(case_name, e)) return e;
    }
    return "";
}

}  // namespace rocal_test
