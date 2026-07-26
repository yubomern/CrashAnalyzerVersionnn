#pragma once
#include "CrashInfo.h"
#include <string>

// Maps signal + frame/siginfo evidence to a crash_type, root_cause and
// a confidence level. Mirrors the per-signal logic from the project's
// C++ port of the original Python analyzer (CoreFileParser v4.3).
class PatternMatcher {
public:
    static void classify(CrashInfo& info);

private:
    static void classifySigsegv(CrashInfo& info);
    static void classifySigabrt(CrashInfo& info);
    static void classifySigfpe(CrashInfo& info);
    static void classifySigill(CrashInfo& info);
    static void classifySigbus(CrashInfo& info);
    static void classifySigtrap(CrashInfo& info);
    static bool looksRecursive(const CrashInfo& info);



 

    static void classifySighup(CrashInfo&);
    static void classifySigint(CrashInfo&);
    static void classifySigquit(CrashInfo&);
    static void classifySigkill(CrashInfo&);
    static void classifySigusr1(CrashInfo&);
    static void classifySigusr2(CrashInfo&);
    static void classifySigpipe(CrashInfo&);
    static void classifySigalrm(CrashInfo&);
    static void classifySigterm(CrashInfo&);
    static void classifySigstkflt(CrashInfo&);
    static void classifySigchld(CrashInfo&);
    static void classifySigcont(CrashInfo&);
    static void classifySigstop(CrashInfo&);
    static void classifySigtstp(CrashInfo&);
    static void classifySigttin(CrashInfo&);
    static void classifySigttou(CrashInfo&);
    static void classifySigurg(CrashInfo&);
    static void classifySigxcpu(CrashInfo&);
    static void classifySigxfsz(CrashInfo&);
    static void classifySigvtalrm(CrashInfo&);
    static void classifySigprof(CrashInfo&);
    static void classifySigwinch(CrashInfo&);
    static void classifySigio(CrashInfo&);
    static void classifySigpwr(CrashInfo&);
    static void classifySigsys(CrashInfo&);
};
