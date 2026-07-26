#include "SolutionProposer.h"
#include <map>

void SolutionProposer::propose(CrashInfo& info) {
    // The solution map is static and complete for current types, but new
    // crash types will need updating.
    static const std::map<std::string, std::pair<std::string, std::string>> kSolutions = {
        {"NULL_POINTER_DEREF",
         {"The program tried to read or write through a pointer that was never "
          "initialized or was set to NULL before use.",
          "Check the pointer for NULL before dereferencing it, and verify the "
          "function/allocation that was supposed to set it actually succeeded."}},
        {"STACK_OVERFLOW",
         {"The call stack grew until it exceeded its limit, almost always caused by "
          "unbounded or runaway recursion.",
          "Add a base case / recursion depth guard, or convert the recursive "
          "algorithm to an iterative one."}},
        {"INVALID_MEMORY_ACCESS",
         {"The program accessed a memory address that is not mapped into its "
          "address space, e.g. via a dangling or out-of-bounds pointer.",
          "Run under Valgrind or AddressSanitizer to pinpoint the exact "
          "out-of-bounds access or use-after-free."}},
        {"SEGMENTATION_FAULT",
         {"The process accessed memory it does not have permission to access.",
          "Re-run with AddressSanitizer (-fsanitize=address) for a precise fault location."}},
        {"ASSERTION_FAILURE",
         {"An assert() condition evaluated to false, so the program intentionally "
          "aborted to avoid continuing in an invalid state.",
          "Inspect the failed condition and the program state at that point; fix "
          "the logic that violates the asserted invariant."}},
        {"HEAP_CORRUPTION",
         {"The glibc allocator detected an inconsistency in heap metadata, typically "
          "from a double-free, use-after-free, or a heap buffer overflow.",
          "Rebuild with -fsanitize=address,undefined and re-run to get an exact "
          "stack trace for the corrupting write."}},
        {"ABORT",
         {"The program called abort() directly or via a library that detected a "
          "fatal error.",
          "Check surrounding log output and any library-specific error codes "
          "leading up to the abort."}},
        {"ARITHMETIC_ERROR",
         {"A floating point exception was raised, most commonly an integer "
          "division by zero.",
          "Validate divisors and guard against zero before performing the division."}},
        {"ILLEGAL_INSTRUCTION",
         {"The CPU was asked to execute bytes that are not a valid instruction, "
          "often the result of jumping through a corrupted function pointer.",
          "Check for stack/heap corruption upstream and verify function pointers "
          "before calling through them."}},
        {"BUS_ERROR",
         {"The CPU attempted a misaligned memory access or accessed past the end "
          "of a memory-mapped file.",
          "Check struct alignment/packing and bounds on any mmap'd regions."}},
        {"TRAP",
         {"A trap/breakpoint instruction was executed, which can come from a "
          "debugger, a compiler-inserted stack-protector check, or __builtin_trap().",
          "Check for stack-smashing protector triggers (`*** stack smashing detected ***`) "
          "in program output around the crash."}},
    };

    auto it = kSolutions.find(info.crash_type);
    if (it != kSolutions.end()) {
        info.explanation = it->second.first;
        info.fix = it->second.second;
    } else {
        info.explanation = "Process terminated abnormally; insufficient evidence to "
                            "give a detailed root-cause explanation.";
        info.fix = "Re-run with full debug symbols and re-analyze, or inspect the "
                    "core file manually with gdb.";
    }
}
