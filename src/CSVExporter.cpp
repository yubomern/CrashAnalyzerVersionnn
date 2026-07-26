#include "CSVExporter.h"
#include <filesystem>
#include <fstream>
#include <ostream>

namespace fs = std::filesystem;

namespace {
const char* kHeader =
    "timestamp,core_file,signal,signal_desc,crash_type,root_cause,confidence,"
    "crash_function,crash_file,crash_line,crash_args,fault_address,stack_trace,"
    "explanation,fix";
}

std::string CSVExporter::csvEscape(const std::string& field) {
    bool needsQuoting = field.find(',') != std::string::npos ||
                        field.find('"') != std::string::npos ||
                        field.find('\n') != std::string::npos;
    if (!needsQuoting) return field;
    std::string out = "\"";
    for (char c : field) {
        if (c == '"') out += "\"\"";
        else out += c;
    }
    out += "\"";
    return out;
}

void CSVExporter::writeRow(std::ostream& out, const CrashInfo& info) {
    out << csvEscape(info.timestamp) << ","
        << csvEscape(info.core_file) << ","
        << csvEscape(info.signal) << ","
        << csvEscape(info.signal_desc) << ","
        << csvEscape(info.crash_type) << ","
        << csvEscape(info.root_cause) << ","
        << csvEscape(info.confidence) << ","
        << csvEscape(info.crash_function) << ","
        << csvEscape(info.crash_file) << ","
        << csvEscape(info.crash_line) << ","
        << csvEscape(info.crash_args) << ","
        << csvEscape(info.fault_address) << ","
        << csvEscape(info.stack_trace) << ","
        << csvEscape(info.explanation) << ","
        << csvEscape(info.fix) << "\n";
}

bool CSVExporter::writeHeader(const std::string& path) {
    std::ofstream out(path, std::ios::trunc);
    if (!out.is_open()) return false;
    out << kHeader << "\n";
    out.flush();
    return out.good();
}

bool CSVExporter::append(const std::string& path, const CrashInfo& info) {
    // append() can be called on a path that doesn't exist yet (or exists
    // but is empty), in which case it must write the header first -
    // otherwise the resulting CSV has data rows but no header row.
    std::error_code ec;
    bool needsHeader = !fs::exists(path, ec) || fs::file_size(path, ec) == 0;
    if (needsHeader && !writeHeader(path)) return false;

    std::ofstream out(path, std::ios::app);
    if (!out.is_open()) return false;
    writeRow(out, info);
    out.flush();
    return out.good();
}

bool CSVExporter::writeAll(const std::string& path, const std::vector<CrashInfo>& infos) {
    // Single stream for the header and every row, instead of append()'s
    // open-write-close cycle per row - avoids re-opening (and re-checking
    // for a pre-existing header on) the same file N times over.
    std::ofstream out(path, std::ios::trunc);
    if (!out.is_open()) return false;

    out << kHeader << "\n";
    for (const auto& info : infos) {
        writeRow(out, info);
    }
    out.flush();
    return out.good();
}
