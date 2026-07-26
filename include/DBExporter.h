#pragma once
#include "CrashInfo.h"
#include <string>
#include <vector>

// Forward-declared instead of #include <sqlite3.h> here: nothing in this
// header needs the full type, only a pointer to it, so keeping the
// dependency out of the header avoids leaking sqlite3.h into every
// translation unit that includes DBExporter.h.
struct sqlite3;

// Persists crash records to a SQLite database (crash_report.db).
// Same 15-column schema as CSVExporter/JSONExporter, plus a normalized
// "frames" table for the per-frame backtrace, and an auto-increment
// primary key so the dashboard can query/filter/sort efficiently
// instead of re-parsing CSV/JSON on every run.
class DBExporter {
public:
    // Opens (creating if needed) the DB at `path`, creates the schema if
    // missing, and inserts all crash records. Existing rows are kept;
    // each run just appends new crashes (crash_report.db grows over time,
    // which is what makes it useful as a history for the dashboard).
    static bool writeAll(const std::string& path, const std::vector<CrashInfo>& infos);

private:
    static bool ensureSchema(sqlite3* db);
    static bool insertCrash(sqlite3* db, const CrashInfo& info);
};
