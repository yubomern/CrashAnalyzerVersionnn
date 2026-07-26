#pragma once
#include "CrashInfo.h"
#include <iosfwd>
#include <string>
#include <vector>

// Writes crash records to the project's fixed 15-column CSV schema:
// timestamp, core_file, signal, signal_desc, crash_type, root_cause,
// confidence, crash_function, crash_file, crash_line, crash_args,
// fault_address, stack_trace, explanation, fix
class CSVExporter {
public:
    static bool writeHeader(const std::string& path);
    static bool append(const std::string& path, const CrashInfo& info);
    static bool writeAll(const std::string& path, const std::vector<CrashInfo>& infos);

private:
    static std::string csvEscape(const std::string& field);
    static void writeRow(std::ostream& out, const CrashInfo& info);
};
