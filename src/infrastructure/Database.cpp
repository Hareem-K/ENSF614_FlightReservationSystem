#include "frs/infrastructure/Database.h"
#include "frs/infrastructure/SQLiteApi.h"
#include <cerrno>
#include <climits>
#include <cstdio>
#include <cstring>
#include <limits>
#include <set>
#include <sstream>
#include <utility>

namespace frs {
namespace {
[[noreturn]] void databaseError(sqlite3* db, const std::string& context) {
    throw AppError(context + ": " + (db ? sqlite3_errmsg(db) : "SQLite connection unavailable"));
}

void requireRuntime() {
    if (sqlite3_libversion_number() < 3037000)
        throw AppError("SQLite 3.37.0 or newer is required; found " + std::string(sqlite3_libversion()));
}

void executeRaw(sqlite3* db, const std::string& sql) {
    char* error = nullptr;
    const int result = sqlite3_exec(db, sql.c_str(), nullptr, nullptr, &error);
    if (result != SQLITE_OK) {
        const std::string detail = error ? error : sqlite3_errmsg(db);
        sqlite3_free(error);
        throw AppError("Database command failed: " + detail);
    }
    sqlite3_free(error);
}

void configure(sqlite3* db) {
    if (sqlite3_extended_result_codes(db, 1) != SQLITE_OK)
        databaseError(db, "Cannot enable SQLite extended errors");
    if (sqlite3_busy_timeout(db, 5000) != SQLITE_OK)
        databaseError(db, "Cannot set SQLite busy timeout");
    executeRaw(db, "PRAGMA foreign_keys = ON; PRAGMA recursive_triggers = ON;");
    for (const char* pragma : {"PRAGMA foreign_keys", "PRAGMA recursive_triggers"}) {
        Statement check(db, pragma);
        if (!check.step() || check.integer(0) != 1)
            throw AppError("Required SQLite foreign-key/trigger configuration is unavailable");
    }
}

sqlite3* openExisting(const std::filesystem::path& path) {
    requireRuntime();
    sqlite3* handle = nullptr;
    const std::string name = path.u8string();
    const int result = sqlite3_open_v2(name.c_str(), &handle,
        SQLITE_OPEN_READWRITE | SQLITE_OPEN_FULLMUTEX, nullptr);
    if (result != SQLITE_OK) {
        const std::string message = handle ? sqlite3_errmsg(handle) : "Cannot allocate SQLite connection";
        if (handle) sqlite3_close_v2(handle);
        throw AppError("Cannot open database " + name + ": " + message);
    }
    try {
        if (sqlite3_db_readonly(handle, "main") != 0)
            throw AppError("The application requires a writable database: " + name);
        configure(handle);
        return handle;
    } catch (...) {
        sqlite3_close_v2(handle);
        throw;
    }
}

void requireSchemaVersion(sqlite3* db) {
    Statement version(db, "PRAGMA user_version");
    if (!version.step() || version.integer(0) != 1)
        throw AppError("This database is not the finalized Flight Reservation System schema (version 1). Initialize a fresh database with the supplied schema and seed.");
}

std::vector<std::string> verifyHandle(sqlite3* db) {
    std::vector<std::string> issues;
    Statement version(db, "PRAGMA user_version");
    if (!version.step() || version.integer(0) != 1)
        issues.emplace_back("Expected schema user_version=1");

    const std::set<std::string> expectedTables{
        "users", "airports", "aircraft", "routes", "flights", "reservations",
        "payments", "promotions", "customer_promotions"
    };
    std::set<std::string> actualTables;
    Statement tableQuery(db, "SELECT name FROM sqlite_schema WHERE type='table' AND name NOT LIKE 'sqlite_%'");
    while (tableQuery.step()) actualTables.insert(tableQuery.text(0));
    bool missingTable = false;
    for (const auto& table : expectedTables) {
        if (actualTables.count(table) == 0) {
            issues.push_back("Required table is missing: " + table);
            missingTable = true;
        }
    }
    for (const auto& table : actualTables)
        if (expectedTables.count(table) == 0) issues.push_back("Unexpected application table: " + table);

    const std::vector<std::pair<std::string, std::string>> requiredObjects{
        {"trigger", "users_customer_role_guard"},
        {"trigger", "reservations_insert_guard"},
        {"trigger", "reservations_update_guard"},
        {"trigger", "reservations_sync_pending_payment_amount"},
        {"trigger", "reservations_keep_history"},
        {"trigger", "payments_insert_guard"},
        {"trigger", "payments_update_guard"},
        {"trigger", "payments_confirm_reservation"},
        {"trigger", "payments_keep_history"},
        {"trigger", "aircraft_capacity_guard"},
        {"trigger", "flights_aircraft_guard"},
        {"trigger", "flights_status_guard"},
        {"trigger", "customer_promotions_insert_guard"},
        {"trigger", "customer_promotions_immutable"},
        {"trigger", "customer_promotions_keep_history"},
        {"trigger", "promotions_validity_guard"},
        {"index", "reservations_active_seat"},
        {"index", "reservations_customer_history"},
        {"index", "flights_search"},
        {"index", "flights_aircraft"},
        {"view", "flight_availability"},
        {"view", "reservation_history"}
    };
    for (const auto& object : requiredObjects) {
        Statement query(db, "SELECT 1 FROM sqlite_schema WHERE type=? AND name=?");
        query.bind(1, object.first).bind(2, object.second);
        if (!query.step()) issues.push_back("Required " + object.first + " is missing: " + object.second);
    }
    // Do not issue application queries against an unrelated/partially initialized DB.
    if (missingTable) return issues;

    Statement integrity(db, "PRAGMA integrity_check");
    bool sawIntegrityResult = false;
    while (integrity.step()) {
        sawIntegrityResult = true;
        const auto result = integrity.text(0);
        if (result != "ok") issues.push_back("Integrity check: " + result);
    }
    if (!sawIntegrityResult) issues.emplace_back("Integrity check returned no result");
    Statement foreignKeys(db, "PRAGMA foreign_key_check");
    while (foreignKeys.step()) {
        issues.push_back("Foreign-key violation in " + foreignKeys.text(0)
            + " at row " + std::to_string(foreignKeys.integer(1))
            + ", parent " + foreignKeys.text(2));
    }

    const std::vector<std::pair<std::string, std::string>> invariants{
        {"Noncustomer reservation owner",
            "SELECT COUNT(*) FROM reservations r JOIN users u ON u.user_id=r.customer_id WHERE u.role<>'CUSTOMER'"},
        {"Noncustomer promotion owner",
            "SELECT COUNT(*) FROM customer_promotions c JOIN users u ON u.user_id=c.customer_id WHERE u.role<>'CUSTOMER'"},
        {"Duplicate active flight/seat",
            "SELECT COUNT(*) FROM (SELECT flight_id,seat_number FROM reservations WHERE status IN ('PENDING','CONFIRMED') GROUP BY flight_id,seat_number HAVING COUNT(*)>1)"},
        {"Active seat outside aircraft capacity or noncanonical label",
            "SELECT COUNT(*) FROM reservations r JOIN flights f ON f.flight_id=r.flight_id JOIN aircraft a ON a.aircraft_id=f.aircraft_id WHERE r.status IN ('PENDING','CONFIRMED') AND (CAST(r.seat_number AS INTEGER)<1 OR CAST(r.seat_number AS INTEGER)>a.capacity OR CAST(CAST(r.seat_number AS INTEGER) AS TEXT)<>r.seat_number)"},
        {"Active reservations exceed aircraft capacity",
            "SELECT COUNT(*) FROM (SELECT f.flight_id FROM flights f JOIN aircraft a ON a.aircraft_id=f.aircraft_id JOIN reservations r ON r.flight_id=f.flight_id WHERE r.status IN ('PENDING','CONFIRMED') GROUP BY f.flight_id,a.capacity HAVING COUNT(*)>a.capacity)"},
        {"Confirmed reservation without matching successful payment",
            "SELECT COUNT(*) FROM reservations r LEFT JOIN payments p ON p.reservation_id=r.reservation_id WHERE r.status='CONFIRMED' AND (p.payment_id IS NULL OR p.status<>'SUCCESSFUL' OR p.amount_cents<>r.total_amount_cents)"},
        {"Successful payment without a consistent reservation",
            "SELECT COUNT(*) FROM payments p JOIN reservations r ON r.reservation_id=p.reservation_id WHERE p.status='SUCCESSFUL' AND (r.status NOT IN ('CONFIRMED','CANCELLED') OR p.amount_cents<>r.total_amount_cents)"},
        {"Pending reservation/payment amount mismatch",
            "SELECT COUNT(*) FROM payments p JOIN reservations r ON r.reservation_id=p.reservation_id WHERE r.status='PENDING' AND p.amount_cents<>r.total_amount_cents"},
        {"Duplicate payment record",
            "SELECT COUNT(*) FROM (SELECT reservation_id FROM payments GROUP BY reservation_id HAVING COUNT(*)>1)"},
        {"Duplicate customer/month promotion",
            "SELECT COUNT(*) FROM (SELECT customer_id,display_month FROM customer_promotions GROUP BY customer_id,display_month HAVING COUNT(*)>1)"},
        {"Promotion display outside validity or wrong month",
            "SELECT COUNT(*) FROM customer_promotions c JOIN promotions p ON p.promotion_id=c.promotion_id WHERE substr(c.shown_at,1,7)<>c.display_month OR date(c.shown_at) IS NULL OR date(c.shown_at) NOT BETWEEN p.start_date AND p.end_date"},
        {"Active booking on a cancelled flight or pending hold on an archived flight",
            "SELECT COUNT(*) FROM reservations r JOIN flights f ON f.flight_id=r.flight_id WHERE (f.status='CANCELLED' AND r.status IN ('PENDING','CONFIRMED')) OR (f.status='ARCHIVED' AND r.status='PENDING')"}
    };
    for (const auto& invariant : invariants) {
        try {
            Statement query(db, invariant.second);
            if (!query.step()) issues.push_back("Audit returned no result: " + invariant.first);
            else if (query.integer(0) != 0)
                issues.push_back(invariant.first + ": " + std::to_string(query.integer(0)) + " row(s)");
        } catch (const AppError& error) {
            issues.push_back("Cannot audit " + invariant.first + ": " + error.what());
        }
    }
    return issues;
}

} // namespace

Statement::Statement(sqlite3* db, const std::string& sql) : db_(db) {
    if (!db_) throw AppError("Cannot prepare a statement without a database connection");
    if (sql.size() > static_cast<std::size_t>(INT_MAX)) throw AppError("SQL statement is too large");
    const char* tail = nullptr;
    const int result = sqlite3_prepare_v2(db_, sql.c_str(), static_cast<int>(sql.size()), &stmt_, &tail);
    if (result != SQLITE_OK) {
        if (stmt_) sqlite3_finalize(stmt_);
        stmt_ = nullptr;
        databaseError(db_, "Cannot prepare database statement");
    }
    if (!stmt_) throw AppError("Cannot prepare an empty SQL statement");
    // The prepared-statement API deliberately accepts one SQL statement only.
    // Trusted multi-statement schema scripts use Database::execute instead.
    while (tail && *tail && (*tail == ' ' || *tail == '\t' || *tail == '\r' || *tail == '\n' || *tail == ';')) ++tail;
    if (tail && *tail) {
        sqlite3_finalize(stmt_);
        stmt_ = nullptr;
        throw AppError("Prepared statements must contain exactly one SQL statement");
    }
}

Statement::~Statement() { if (stmt_) sqlite3_finalize(stmt_); }
Statement::Statement(Statement&& other) noexcept : db_(other.db_), stmt_(other.stmt_) {
    other.db_ = nullptr;
    other.stmt_ = nullptr;
}
Statement& Statement::bind(int index, std::int64_t value) {
    if (sqlite3_bind_int64(stmt_, index, static_cast<sqlite3_int64>(value)) != SQLITE_OK)
        databaseError(db_, "Cannot bind integer parameter");
    return *this;
}
Statement& Statement::bind(int index, int value) {
    if (sqlite3_bind_int(stmt_, index, value) != SQLITE_OK) databaseError(db_, "Cannot bind integer parameter");
    return *this;
}
Statement& Statement::bind(int index, double value) {
    if (sqlite3_bind_double(stmt_, index, value) != SQLITE_OK) databaseError(db_, "Cannot bind numeric parameter");
    return *this;
}
Statement& Statement::bind(int index, const std::string& value) {
    if (value.size() > static_cast<std::size_t>(INT_MAX)) throw AppError("Database text value is too large");
    if (sqlite3_bind_text(stmt_, index, value.c_str(), static_cast<int>(value.size()), SQLITE_TRANSIENT) != SQLITE_OK)
        databaseError(db_, "Cannot bind text parameter");
    return *this;
}
Statement& Statement::bind(int index, const char* value) {
    return value ? bind(index, std::string(value)) : bindNull(index);
}
Statement& Statement::bind(int index, const std::optional<std::string>& value) {
    return value ? bind(index, *value) : bindNull(index);
}
Statement& Statement::bindNull(int index) {
    if (sqlite3_bind_null(stmt_, index) != SQLITE_OK) databaseError(db_, "Cannot bind null parameter");
    return *this;
}
bool Statement::step() {
    const int result = sqlite3_step(stmt_);
    if (result == SQLITE_ROW) return true;
    if (result == SQLITE_DONE) return false;
    databaseError(db_, "Database statement failed");
}
void Statement::run() {
    if (step()) throw AppError("A command unexpectedly returned result rows");
}
Id Statement::integer(int column) const { return static_cast<Id>(sqlite3_column_int64(stmt_, column)); }
double Statement::real(int column) const { return sqlite3_column_double(stmt_, column); }
std::string Statement::text(int column) const {
    const unsigned char* value = sqlite3_column_text(stmt_, column);
    if (!value) return {};
    return {reinterpret_cast<const char*>(value), static_cast<std::size_t>(sqlite3_column_bytes(stmt_, column))};
}
std::optional<std::string> Statement::optionalText(int column) const {
    return isNull(column) ? std::nullopt : std::optional<std::string>(text(column));
}
bool Statement::isNull(int column) const { return sqlite3_column_type(stmt_, column) == SQLITE_NULL; }

Database::Database(const std::filesystem::path& path) : path_(path) {
    std::error_code error;
    if (path_.empty() || !std::filesystem::is_regular_file(path_, error))
        throw AppError("Database file does not exist or is not a regular file: " + path_.u8string());
    db_ = openExisting(path_);
    try {
        requireSchemaVersion(db_);
        const auto issues = verifyHandle(db_);
        if (!issues.empty()) throw AppError("Database validation failed: " + issues.front());
    }
    catch (...) { sqlite3_close_v2(db_); db_ = nullptr; throw; }
}
Database::~Database() {
    if (db_) {
        rollback();
        sqlite3_close_v2(db_);
    }
}

void Database::initialize(const std::filesystem::path& path, const std::string& schema, const std::string& seed) {
    requireRuntime();
    if (path.empty()) throw AppError("Choose a database filename");
    std::error_code error;
    if (!path.parent_path().empty()) {
        std::filesystem::create_directories(path.parent_path(), error);
        if (error) throw AppError("Cannot create database directory: " + error.message());
    }
    // Exclusive creation is essential: checking exists() and then opening would
    // leave a race that could overwrite somebody else's existing database.
#ifdef _WIN32
    std::FILE* created = _wfopen(path.c_str(), L"wbx");
#else
    std::FILE* created = std::fopen(path.c_str(), "wbx");
#endif
    if (!created) throw AppError("Cannot exclusively create database (it may already exist): "
        + path.u8string() + ": " + std::strerror(errno));
    if (std::fclose(created) != 0) {
        std::filesystem::remove(path, error);
        throw AppError("Cannot close the newly created database file");
    }
    sqlite3* handle = nullptr;
    try {
        handle = openExisting(path);
        executeRaw(handle, "BEGIN IMMEDIATE");
        executeRaw(handle, schema);
        executeRaw(handle, seed);
        requireSchemaVersion(handle);
        const auto issues = verifyHandle(handle);
        if (!issues.empty()) throw AppError("New database failed verification: " + issues.front());
        // Supplied schema/seed scripts are transaction-free; reject scripts that
        // accidentally commit the setup transaction before verification finishes.
        if (sqlite3_get_autocommit(handle))
            throw AppError("Initialization scripts must not commit their own transaction");
        executeRaw(handle, "COMMIT");
        sqlite3_close_v2(handle);
    } catch (...) {
        if (handle) {
            sqlite3_exec(handle, "ROLLBACK", nullptr, nullptr, nullptr);
            sqlite3_close_v2(handle);
        }
        // This path was created exclusively by this call; pre-existing files
        // never reach this cleanup branch.
        std::filesystem::remove(path, error);
        throw;
    }
}

void Database::execute(const std::string& sql) { executeRaw(db_, sql); }
Id Database::lastInsertId() const { return static_cast<Id>(sqlite3_last_insert_rowid(db_)); }
int Database::changes() const { return sqlite3_changes(db_); }
std::string Database::sqliteVersion() const { return sqlite3_libversion(); }
std::vector<std::string> Database::verify() { return verifyHandle(db_); }
void Database::begin() {
    if (!sqlite3_get_autocommit(db_)) throw AppError("Nested database transactions are not supported");
    execute("BEGIN IMMEDIATE");
}
void Database::commit() { execute("COMMIT"); }
void Database::rollback() noexcept {
    if (db_ && !sqlite3_get_autocommit(db_)) sqlite3_exec(db_, "ROLLBACK", nullptr, nullptr, nullptr);
}
} // namespace frs
