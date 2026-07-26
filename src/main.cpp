#include "CoreFileParser.h"
#include "PatternMatcher.h"
#include "SolutionProposer.h"
#include "CSVExporter.h"
#include "JSONExporter.h"
#include "DBExporter.h"

#include <array>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <iostream>
#include <memory>
#include <string>
#include <vector>

namespace fs = std::filesystem;

namespace {

std::string execCapture(const std::string& cmd) {
    std::array<char, 4096> buffer{};
    std::string result;
    std::unique_ptr<FILE, decltype(&pclose)> pipe(popen((cmd + " 2>&1").c_str(), "r"), pclose);
    if (!pipe) return result;
    size_t n;
    while ((n = fread(buffer.data(), 1, buffer.size(), pipe.get())) > 0) {
        result.append(buffer.data(), n);
    }
    return result;
}

// Single-quotes a string for safe inclusion in a shell command line,
// escaping any embedded single quotes. Mirrors CoreFileParser's
// shellQuote() - needed here too since isCoreFile() shells out to `file`.
std::string shellQuote(const std::string& s) {
    std::string out = "'";
    for (char c : s) {
        if (c == '\'') out += "'\\''";
        else out += c;
    }
    out += "'";
    return out;
}

bool isCoreFile(const fs::path& p) {
    std::string out = execCapture("file " + shellQuote(p.string()));
    bool mentionsCoreFile = out.find("core file") != std::string::npos;
    bool mentionsElfAndCore =
        out.find("ELF") != std::string::npos && out.find("core") != std::string::npos;
    return mentionsCoreFile || mentionsElfAndCore;
}

void printUsage(const char* prog) {
    std::cerr << "Usage: " << prog << " --cores <directory> [--exe <executable>] "
              << "[--out <output_dir>] [--db <path_to.db>]\n"
              << "  --cores <dir>   Directory containing one or more core dump files\n"
              << "  --exe <path>    Executable that produced the core (optional, "
              << "auto-detected if omitted)\n"
              << "  --out <dir>     Output directory for CSV/JSON/DB reports "
              << "(default: current directory)\n"
              << "  --db <path>     SQLite DB file to write to "
              << "(default: <out>/crash_report.db)\n";
}

} // namespace

int main(int argc, char** argv) {
    std::string coresDir, exeHint, outDir = ".", dbPath;

    for (int i = 1; i < argc; ++i) {
        std::string arg = argv[i];
        if (arg == "--cores" && i + 1 < argc) {
            coresDir = argv[++i];
        } else if (arg == "--exe" && i + 1 < argc) {
            exeHint = argv[++i];
        } else if (arg == "--out" && i + 1 < argc) {
            outDir = argv[++i];
        } else if (arg == "--db" && i + 1 < argc) {
            dbPath = argv[++i];
        } else if (arg == "-h" || arg == "--help") {
            printUsage(argv[0]);
            return EXIT_SUCCESS;
        } else {
            std::cerr << "Unknown argument: " << arg << "\n";
            printUsage(argv[0]);
            return EXIT_FAILURE;
        }
    }

    if (coresDir.empty()) {
        std::cerr << "Error: --cores <directory> is required\n";
        printUsage(argv[0]);
        return EXIT_FAILURE;
    }

    if (!fs::exists(coresDir) || !fs::is_directory(coresDir)) {
        std::cerr << "Error: '" << coresDir << "' is not a valid directory\n";
        return EXIT_FAILURE;
    }

    std::error_code ec;
    fs::create_directories(outDir, ec);
    if (ec && !fs::is_directory(outDir)) {
        std::cerr << "Error: could not create output directory '" << outDir
                   << "': " << ec.message() << "\n";
        return EXIT_FAILURE;
    }

    std::vector<CrashInfo> results;

    std::cout << "=== Crash Analyzer (C++) ===\n";
    std::cout << "Scanning: " << coresDir << "\n\n";

    for (const auto& entry : fs::directory_iterator(coresDir)) {
        if (!entry.is_regular_file()) continue;
        const fs::path& path = entry.path();

        if (!isCoreFile(path)) {
            std::cout << "[SKIP] " << path.filename().string() << " (not a core file)\n";
            continue;
        }

        std::cout << "[ANALYZING] " << path.filename().string() << " ... ";
        std::cout.flush();

        CrashInfo info = CoreFileParser::parse(path.string(), exeHint);
        PatternMatcher::classify(info);
        SolutionProposer::propose(info);
        results.push_back(info);

        if (info.parse_ok) {
            std::cout << "OK [" << info.signal << " / " << info.crash_type << "]\n";
            // parse_ok only asserts that *some* signal/backtrace was
            // parsed - it doesn't mean GDB was fully happy. CoreFileParser
            // still surfaces non-fatal warnings (e.g. "core file may not
            // match ...") through error_message in that case, so show it
            // instead of silently dropping it.
            if (!info.error_message.empty()) {
                std::cout << "    Warning: " << info.error_message << "\n";
            }
        } else {
            std::cout << "FAILED (" << info.error_message << ")\n";
        }
    }

    if (results.empty()) {
        std::cout << "\nNo core files found in " << coresDir << "\n";
        return EXIT_SUCCESS;
    }

    std::string csvPath = (fs::path(outDir) / "crash_report.csv").string();
    std::string jsonPath = (fs::path(outDir) / "crash_report.json").string();
    if (dbPath.empty()) {
        dbPath = (fs::path(outDir) / "crash_report.db").string();
    }

    CSVExporter::writeAll(csvPath, results);
    JSONExporter::writeAll(jsonPath, results);
    bool dbOk = DBExporter::writeAll(dbPath, results);
    if (!dbOk) {
        std::cerr << "Warning: failed to write SQLite DB at " << dbPath << "\n";
    }

    std::cout << "\n=== Summary ===\n";
    for (const auto& info : results) {
        std::cout << "- " << fs::path(info.core_file).filename().string() << ": "
                  << info.signal << " (" << info.signal_desc << ") -> "
                  << info.crash_type << " in " << info.crash_function
                  << " [" << info.crash_file << ":" << info.crash_line << "]\n";
        std::cout << "    Root cause: " << info.root_cause << "\n";
        std::cout << "    Fix: " << info.fix << "\n";
    }

    std::cout << "\nReports written:\n  " << csvPath << "\n  " << jsonPath
               << "\n  " << dbPath << (dbOk ? "" : " (FAILED)") << "\n";

    return EXIT_SUCCESS;
}
