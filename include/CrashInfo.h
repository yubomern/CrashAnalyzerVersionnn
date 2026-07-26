#pragma once
#include <string>
#include <vector>

// One stack frame extracted from a GDB backtrace.
struct StackFrame {
    int index = 0;
    std::string function;
    std::string file;
    std::string line;
    std::string args;
    std::string address;
};

// Full structured result for a single core file, matching the
// 15-column schema used across the project (CSV + JSON export).
struct CrashInfo {
    std::string timestamp;
    std::string core_file;
    std::string executable;     // not in the 15-col schema, kept for internal use / report header
    std::string signal;         // e.g. SIGSEGV
    std::string signal_desc;    // e.g. Segmentation fault
    std::string crash_type;     // e.g. NULL_POINTER_DEREF, BUFFER_OVERFLOW, STACK_OVERFLOW...
    std::string root_cause;     // human readable cause
    std::string confidence;     // HIGH / MEDIUM / LOW
    std::string crash_function;
    std::string crash_file;
    std::string crash_line;
    std::string crash_args;
    std::string fault_address;
    std::string stack_trace;    // flattened, newline-escaped backtrace
    std::string explanation;
    std::string fix;

    std::vector<StackFrame> frames;
    bool parse_ok = false;
    std::string error_message;
};
