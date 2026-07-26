#pragma once
#include "CrashInfo.h"
#include <string>
#include <vector>

// Writes crash records as a JSON array, same field set as the CSV
// schema plus the full per-frame backtrace breakdown.
//
// Serialization is done with nlohmann/json (single header, vendored via
// the system package nlohmann-json3-dev / <nlohmann/json.hpp>) instead of
// hand-built strings, so escaping (quotes, backslashes, control
// characters, and multi-byte UTF-8) is handled correctly by the library
// rather than by a bespoke jsonEscape() implementation here.
class JSONExporter {
public:
    static bool writeAll(const std::string& path, const std::vector<CrashInfo>& infos);
};
