#pragma once
#include "CrashInfo.h"

// Generates a human-readable explanation and a suggested fix for a
// classified crash, keyed mainly off crash_type / signal.
class SolutionProposer {
public:
    static void propose(CrashInfo& info);
};
