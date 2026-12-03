// Copyright (c) 2025 Advanced Micro Devices, Inc.
//
// The attribution verdict. Given three tolerance-aware comparisons on the *same* decoded
// buffer - A (rocAL output), K (a direct rppt_* call) and R (an independent host reference
// vendored from RPP #11802, with no kernel call) - decide which layer a failure belongs to.
// Pure CPU (no gtest/rocAL/RPP) so the selftest can check the truth table directly.
//
// The broad op grid only has A and K (K is cheap, R is not), so it can only ever say "rocAL
// issue" on a mismatch - which is correct, because A and K share the kernel, so any A!=K is
// marshalling. The anchor set adds R, and R is the only thing that can attribute "RPP issue":
// if rocAL faithfully drove RPP (A==K) yet both disagree with the definition (K!=R), the fault
// is the kernel, not rocAL. See TESTING.md.
#ifndef ROCAL_TEST_FRAMEWORK_ATTRIBUTION_H
#define ROCAL_TEST_FRAMEWORK_ATTRIBUTION_H

namespace rocal_test {

enum class Verdict {
    Pass,                  // A==K and K==R
    RocalIssue,            // A!=K: rocAL/amd_rpp marshalling diverged from a direct kernel call
    RppIssue,              // A==K but K!=R: rocAL drove RPP faithfully, RPP disagrees with the definition
    RocalPathDivergence,   // A!=K but A==R: suspicious - flag likely oracle/test setup mismatch
};

// Verdict from the three tolerance-aware near/not-near flags.
//   a_near_k : A within tolerance of K
//   k_near_r : K within tolerance of R
//   a_near_r : A within tolerance of R
inline Verdict Attribute(bool a_near_k, bool k_near_r, bool a_near_r) {
    if (a_near_k) {
        return k_near_r ? Verdict::Pass : Verdict::RppIssue;
    }
    // A disagreed with a direct kernel call on identical input.
    return a_near_r ? Verdict::RocalPathDivergence : Verdict::RocalIssue;
}

inline bool IsPass(Verdict v) { return v == Verdict::Pass; }

inline const char* ToString(Verdict v) {
    switch (v) {
        case Verdict::Pass:                return "PASS";
        case Verdict::RocalIssue:          return "ROCAL_ISSUE";
        case Verdict::RppIssue:            return "RPP_ISSUE";
        case Verdict::RocalPathDivergence: return "ROCAL_PATH_DIVERGENCE";
    }
    return "UNKNOWN";
}

// One-line human explanation for the console/report.
inline const char* Explain(Verdict v) {
    switch (v) {
        case Verdict::Pass:
            return "rocAL == direct rppt_* == independent reference";
        case Verdict::RocalIssue:
            return "rocAL output diverged from a direct rppt_* call on identical input "
                   "-> rocAL / amd_rpp marshalling";
        case Verdict::RppIssue:
            return "rocAL drove RPP faithfully (A==K) but both disagree with the independent "
                   "reference -> RPP kernel (or a stale pinned reference; check the banner)";
        case Verdict::RocalPathDivergence:
            return "rocAL matches the independent reference but not the direct rppt_* call "
                   "-> likely an oracle/test-setup mismatch, triage before filing";
    }
    return "unknown verdict";
}

}  // namespace rocal_test

#endif  // ROCAL_TEST_FRAMEWORK_ATTRIBUTION_H
