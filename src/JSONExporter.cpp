#include "JSONExporter.h"
#include <fstream>
#include <nlohmann/json.hpp>

namespace {

// nlohmann::ordered_json (rather than plain nlohmann::json) preserves
// insertion order for object keys, so the field order in the output file
// matches the 15-column schema/previous hand-written format instead of
// being re-sorted alphabetically - existing consumers that read the JSON
// positionally/visually keep seeing the same layout.
using nlohmann::ordered_json;

ordered_json frameToJson(const StackFrame& f) {
    return ordered_json{
        {"index", f.index},
        {"function", f.function},
        {"args", f.args},
        {"file", f.file},
        {"line", f.line},
        {"address", f.address},
    };
}

ordered_json crashInfoToJson(const CrashInfo& info) {
    ordered_json j{
        {"timestamp", info.timestamp},
        {"core_file", info.core_file},
        {"executable", info.executable},
        {"signal", info.signal},
        {"signal_desc", info.signal_desc},
        {"crash_type", info.crash_type},
        {"root_cause", info.root_cause},
        {"confidence", info.confidence},
        {"crash_function", info.crash_function},
        {"crash_file", info.crash_file},
        {"crash_line", info.crash_line},
        {"crash_args", info.crash_args},
        {"fault_address", info.fault_address},
        {"stack_trace", info.stack_trace},
        {"explanation", info.explanation},
        {"fix", info.fix},
    };
    ordered_json backtrace = ordered_json::array();
    for (const auto& f : info.frames) backtrace.push_back(frameToJson(f));
    j["backtrace"] = std::move(backtrace);
    return j;
}

}  // namespace

bool JSONExporter::writeAll(const std::string& path, const std::vector<CrashInfo>& infos) {
    std::ofstream out(path, std::ios::trunc);
    if (!out.is_open()) return false;

    ordered_json arr = ordered_json::array();
    for (const auto& info : infos) arr.push_back(crashInfoToJson(info));

    // dump(2): 2-space indent, matching the previous hand-written format.
    out << arr.dump(2) << "\n";
    out.flush();
    return out.good();
}
