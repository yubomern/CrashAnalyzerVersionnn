#pragma once
#include "CrashInfo.h"
#include <string>

// Drives GDB in batch mode against a core file + its originating
// executable, and parses the textual output into a CrashInfo struct.
//
// GDB command set used (intentionally excludes "info registers" -
// register dumps are not part of this project's export schema):
//   set pagination off
//   set width 0
//   file <executable>
//   core-file <core>
//   print $_siginfo
//   bt full
//   frame 0
//   info args
//   info locals
//   info threads
class CoreFileParser {
public:
    // Parses a single core file. `executableHint` may be empty, in which
    // case the parser tries to recover the originating executable path
    // from the core file itself (via `file <core>` / GDB auto-detection).
    static CrashInfo parse(const std::string& coreFilePath,
                            const std::string& executableHint = "");

private:
    static std::string detectExecutable(const std::string& coreFilePath);
    // Given a (possibly stale/relative/foreign-machine) executable path
    // recovered from the core file, tries to locate a real, runnable
    // binary with the same basename near the core file (same dir,
    // ../test_apps, ../bin, ../build, or a shallow recursive search).
    // Returns an absolute path on success, or the original hint unchanged
    // if nothing better could be found.
    static std::string resolveExecutablePath(const std::string& executableHint,
                                               const std::string& coreFilePath);
    static std::string runGdbBatch(const std::string& executable,
                                    const std::string& coreFilePath);
    static void parseSignalSection(const std::string& gdbOutput, CrashInfo& info);
    static void parseBacktraceSection(const std::string& gdbOutput, CrashInfo& info);
    static void parseCrashFrame(CrashInfo& info);
    static std::string nowTimestamp();
};
