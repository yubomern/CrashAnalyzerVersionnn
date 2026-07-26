#include "DBExporter.h"
#if CRASH_ANALYZER_HAS_SQLITE
#include <sqlite3.h>
#include <iostream>

namespace {

const char* kSchemaSQL = R"SQL(
CREATE TABLE IF NOT EXISTS crashes (
    id              INTEGER PRIMARY KEY AUTOINCREMENT,
    timestamp       TEXT,
    core_file       TEXT UNIQUE,
    executable      TEXT,
    signal          TEXT,
    signal_desc     TEXT,
    crash_type      TEXT,
    root_cause      TEXT,
    confidence      TEXT,
    crash_function  TEXT,
    crash_file      TEXT,
    crash_line      TEXT,
    crash_args      TEXT,
    fault_address   TEXT,
    stack_trace     TEXT,
    explanation     TEXT,
    fix             TEXT
);

CREATE TABLE IF NOT EXISTS frames (
    id              INTEGER PRIMARY KEY AUTOINCREMENT,
    crash_id        INTEGER NOT NULL REFERENCES crashes(id) ON DELETE CASCADE,
    frame_index     INTEGER,
    function        TEXT,
    file            TEXT,
    line            TEXT,
    args            TEXT,
    address         TEXT
);

CREATE INDEX IF NOT EXISTS idx_crashes_signal     ON crashes(signal);
CREATE INDEX IF NOT EXISTS idx_crashes_crash_type ON crashes(crash_type);
CREATE INDEX IF NOT EXISTS idx_crashes_timestamp  ON crashes(timestamp);
CREATE INDEX IF NOT EXISTS idx_frames_crash_id    ON frames(crash_id);
)SQL";

bool execSQL(sqlite3* db, const char* sql) {
    char* errMsg = nullptr;
    int rc = sqlite3_exec(db, sql, nullptr, nullptr, &errMsg);
    if (rc != SQLITE_OK) {
        std::cerr << "[DBExporter] SQL error: " << (errMsg ? errMsg : "unknown") << "\n";
        sqlite3_free(errMsg);
        return false;
    }
    return true;
}

void bindText(sqlite3_stmt* stmt, int idx, const std::string& value) {
    sqlite3_bind_text(stmt, idx, value.c_str(), -1, SQLITE_TRANSIENT);
}

} // namespace

bool DBExporter::ensureSchema(sqlite3* db) {
    return execSQL(db, kSchemaSQL);
}

bool DBExporter::insertCrash(sqlite3* db, const CrashInfo& info) {
    // Upsert on core_file: re-running the analyzer on the same core file
    // updates the existing row instead of creating a duplicate.
    const char* upsertSQL =
        "INSERT INTO crashes (timestamp, core_file, executable, signal, signal_desc, "
        "crash_type, root_cause, confidence, crash_function, crash_file, crash_line, "
        "crash_args, fault_address, stack_trace, explanation, fix) "
        "VALUES (?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?) "
        "ON CONFLICT(core_file) DO UPDATE SET "
        "timestamp=excluded.timestamp, executable=excluded.executable, signal=excluded.signal, "
        "signal_desc=excluded.signal_desc, crash_type=excluded.crash_type, "
        "root_cause=excluded.root_cause, confidence=excluded.confidence, "
        "crash_function=excluded.crash_function, crash_file=excluded.crash_file, "
        "crash_line=excluded.crash_line, crash_args=excluded.crash_args, "
        "fault_address=excluded.fault_address, stack_trace=excluded.stack_trace, "
        "explanation=excluded.explanation, fix=excluded.fix;";

    sqlite3_stmt* stmt = nullptr;
    if (sqlite3_prepare_v2(db, upsertSQL, -1, &stmt, nullptr) != SQLITE_OK) {
        std::cerr << "[DBExporter] prepare failed: " << sqlite3_errmsg(db) << "\n";
        return false;
    }

    bindText(stmt, 1, info.timestamp);
    bindText(stmt, 2, info.core_file);
    bindText(stmt, 3, info.executable);
    bindText(stmt, 4, info.signal);
    bindText(stmt, 5, info.signal_desc);
    bindText(stmt, 6, info.crash_type);
    bindText(stmt, 7, info.root_cause);
    bindText(stmt, 8, info.confidence);
    bindText(stmt, 9, info.crash_function);
    bindText(stmt, 10, info.crash_file);
    bindText(stmt, 11, info.crash_line);
    bindText(stmt, 12, info.crash_args);
    bindText(stmt, 13, info.fault_address);
    bindText(stmt, 14, info.stack_trace);
    bindText(stmt, 15, info.explanation);
    bindText(stmt, 16, info.fix);

    int rc = sqlite3_step(stmt);
    sqlite3_finalize(stmt);
    if (rc != SQLITE_DONE) {
        std::cerr << "[DBExporter] insert failed: " << sqlite3_errmsg(db) << "\n";
        return false;
    }

    // Look up the row id (works for both fresh inserts and updates).
    sqlite3_int64 crashId = 0;
    const char* idSQL = "SELECT id FROM crashes WHERE core_file = ?;";
    if (sqlite3_prepare_v2(db, idSQL, -1, &stmt, nullptr) == SQLITE_OK) {
        bindText(stmt, 1, info.core_file);
        if (sqlite3_step(stmt) == SQLITE_ROW) {
            crashId = sqlite3_column_int64(stmt, 0);
        }
        sqlite3_finalize(stmt);
    }
    if (crashId == 0) return true; // nothing more to do

    // Replace frames for this crash (simplest way to keep them in sync on re-run).
    const char* delFramesSQL = "DELETE FROM frames WHERE crash_id = ?;";
    if (sqlite3_prepare_v2(db, delFramesSQL, -1, &stmt, nullptr) == SQLITE_OK) {
        sqlite3_bind_int64(stmt, 1, crashId);
        if (sqlite3_step(stmt) != SQLITE_DONE) {
            std::cerr << "[DBExporter] frame delete failed: " << sqlite3_errmsg(db) << "\n";
        }
        sqlite3_finalize(stmt);
    }

    const char* insFrameSQL =
        "INSERT INTO frames (crash_id, frame_index, function, file, line, args, address) "
        "VALUES (?,?,?,?,?,?,?);";
    for (const auto& f : info.frames) {
        if (sqlite3_prepare_v2(db, insFrameSQL, -1, &stmt, nullptr) != SQLITE_OK) {
            std::cerr << "[DBExporter] prepare frame insert failed: "
                       << sqlite3_errmsg(db) << "\n";
            return false;
        }
        sqlite3_bind_int64(stmt, 1, crashId);
        sqlite3_bind_int(stmt, 2, f.index);
        bindText(stmt, 3, f.function);
        bindText(stmt, 4, f.file);
        bindText(stmt, 5, f.line);
        bindText(stmt, 6, f.args);
        bindText(stmt, 7, f.address);
        int rc2 = sqlite3_step(stmt);
        if (rc2 != SQLITE_DONE) {
            std::cerr << "[DBExporter] frame insert failed: " << sqlite3_errmsg(db) << "\n";
            sqlite3_finalize(stmt);
            return false;
        }
        sqlite3_finalize(stmt);
    }

    return true;
}

bool DBExporter::writeAll(const std::string& path, const std::vector<CrashInfo>& infos) {
    sqlite3* db = nullptr;
    if (sqlite3_open(path.c_str(), &db) != SQLITE_OK) {
        std::cerr << "[DBExporter] Could not open DB '" << path << "': "
                   << sqlite3_errmsg(db) << "\n";
        if (db) sqlite3_close(db);
        return false;
    }

    execSQL(db, "PRAGMA foreign_keys = ON;");

    if (!ensureSchema(db)) {
        sqlite3_close(db);
        return false;
    }

    execSQL(db, "BEGIN TRANSACTION;");
    bool ok = true;
    for (const auto& info : infos) {
        if (!insertCrash(db, info)) {
            ok = false;
        }
    }
    execSQL(db, ok ? "COMMIT;" : "ROLLBACK;");

    sqlite3_close(db);
    return ok;
}

#else

#include <iostream>

bool DBExporter::writeAll(const std::string& path, const std::vector<CrashInfo>& infos) {
    (void)path;
    (void)infos;
    std::cerr << "[DBExporter] SQLite support is disabled at build time; skipping DB export.\n";
    return false;
}

#endif
