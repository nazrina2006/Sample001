#include "Database.hpp"
#include <iostream>

namespace daycare {

Database::Database(const std::string& dbPath) : dbPath_(dbPath) {}

Database::~Database() {
    close();
}

bool Database::open() {
    if (sqlite3_open(dbPath_.c_str(), &db_) != SQLITE_OK) {
        std::cerr << "SQLite open error: " << (db_ ? sqlite3_errmsg(db_) : "unknown") << "\n";
        return false;
    }
    execute("PRAGMA foreign_keys = ON;");
    return true;
}

void Database::close() {
    if (db_) {
        sqlite3_close(db_);
        db_ = nullptr;
    }
}

bool Database::execute(const std::string& sql) const {
    if (!db_) return false;
    char* errMsg = nullptr;
    int rc = sqlite3_exec(db_, sql.c_str(), nullptr, nullptr, &errMsg);
    if (rc != SQLITE_OK) {
        std::cerr << "SQLite error: " << (errMsg ? errMsg : "unknown") << "\n";
        sqlite3_free(errMsg);
        return false;
    }
    return true;
}

bool Database::initializeSchema() {
    const std::string schema = R"SQL(
        CREATE TABLE IF NOT EXISTS administrators (
            id INTEGER PRIMARY KEY AUTOINCREMENT,
            username TEXT NOT NULL UNIQUE,
            password_hash TEXT NOT NULL,
            full_name TEXT
        );

        CREATE TABLE IF NOT EXISTS children (
            id TEXT PRIMARY KEY,
            name TEXT NOT NULL,
            age INTEGER NOT NULL,
            dob TEXT,
            room TEXT,
            parent_name TEXT,
            contact_number TEXT,
            address TEXT,
            notes TEXT
        );

        CREATE TABLE IF NOT EXISTS authorised_persons (
            id INTEGER PRIMARY KEY AUTOINCREMENT,
            child_id TEXT NOT NULL,
            name TEXT NOT NULL,
            relationship TEXT NOT NULL,
            contact_number TEXT,
            FOREIGN KEY (child_id) REFERENCES children(id) ON DELETE CASCADE
        );

        CREATE TABLE IF NOT EXISTS drop_off_records (
            record_id TEXT PRIMARY KEY,
            child_id TEXT NOT NULL,
            drop_off_date TEXT NOT NULL,
            drop_off_time TEXT NOT NULL,
            staff_name TEXT NOT NULL,
            notes TEXT,
            FOREIGN KEY (child_id) REFERENCES children(id) ON DELETE CASCADE
        );

        CREATE TABLE IF NOT EXISTS pickup_records (
            pickup_id TEXT PRIMARY KEY,
            drop_off_record_id TEXT NOT NULL,
            child_id TEXT NOT NULL,
            pickup_date TEXT NOT NULL,
            pickup_time TEXT NOT NULL,
            picked_up_by TEXT NOT NULL,
            relationship TEXT NOT NULL,
            notes TEXT,
            FOREIGN KEY (drop_off_record_id) REFERENCES drop_off_records(record_id) ON DELETE CASCADE,
            FOREIGN KEY (child_id) REFERENCES children(id) ON DELETE CASCADE
        );
    )SQL";
    return execute(schema);
}

bool Database::insertChild(const Child& child,
                           const std::string& dob,
                           const std::string& parentName,
                           const std::string& parentContact,
                           const std::string& address) {
    if (!db_) return false;
    const char* sql = "INSERT OR REPLACE INTO children (id, name, age, dob, room, address, notes) VALUES (?, ?, ?, ?, ?, ?, ?);";
    sqlite3_stmt* stmt = nullptr;
    if (sqlite3_prepare_v2(db_, sql, -1, &stmt, nullptr) != SQLITE_OK) return false;

    sqlite3_bind_text(stmt, 1, child.id.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 2, child.name.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_int(stmt, 3, child.age);
    sqlite3_bind_text(stmt, 4, dob.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 5, child.room.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 6, address.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 7, child.notes.c_str(), -1, SQLITE_TRANSIENT);

    bool ok = (sqlite3_step(stmt) == SQLITE_DONE);
    sqlite3_finalize(stmt);

    if (ok && !parentName.empty()) {
        const char* pSql = "INSERT INTO parents (child_id, name, contact_number) VALUES (?, ?, ?);";
        sqlite3_stmt* pStmt = nullptr;
        if (sqlite3_prepare_v2(db_, pSql, -1, &pStmt, nullptr) == SQLITE_OK) {
            sqlite3_bind_text(pStmt, 1, child.id.c_str(), -1, SQLITE_TRANSIENT);
            sqlite3_bind_text(pStmt, 2, parentName.c_str(), -1, SQLITE_TRANSIENT);
            sqlite3_bind_text(pStmt, 3, parentContact.c_str(), -1, SQLITE_TRANSIENT);
            sqlite3_step(pStmt);
            sqlite3_finalize(pStmt);
        }
        insertAuthorisedPerson(child.id, parentName, "Parent", parentContact);
    }
    return ok;
}

bool Database::insertAuthorisedPerson(const std::string& childId,
                                      const std::string& name,
                                      const std::string& relationship,
                                      const std::string& contact) {
    if (!db_) return false;
    const char* sql = "INSERT INTO authorised_persons (child_id, name, relationship, contact_number) VALUES (?, ?, ?, ?);";
    sqlite3_stmt* stmt = nullptr;
    if (sqlite3_prepare_v2(db_, sql, -1, &stmt, nullptr) != SQLITE_OK) return false;

    sqlite3_bind_text(stmt, 1, childId.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 2, name.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 3, relationship.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 4, contact.c_str(), -1, SQLITE_TRANSIENT);

    bool ok = (sqlite3_step(stmt) == SQLITE_DONE);
    sqlite3_finalize(stmt);
    return ok;
}

bool Database::insertAttendance(const AttendanceRecord& record) {
    if (!db_) return false;
    const char* sql = "INSERT OR REPLACE INTO attendance_records (record_id, child_id, date, drop_off_time, drop_off_by, pickup_time, picked_up_by, status, notes) VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?);";
    sqlite3_stmt* stmt = nullptr;
    if (sqlite3_prepare_v2(db_, sql, -1, &stmt, nullptr) != SQLITE_OK) return false;

    sqlite3_bind_text(stmt, 1, record.recordId.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 2, record.childId.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 3, record.date.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 4, record.dropOffTime.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 5, record.dropOffBy.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 6, record.pickupTime.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 7, record.pickedUpBy.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 8, record.status.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 9, record.notes.c_str(), -1, SQLITE_TRANSIENT);

    bool ok = (sqlite3_step(stmt) == SQLITE_DONE);
    sqlite3_finalize(stmt);
    return ok;
}

bool Database::updatePickup(const std::string& recordId,
                            const std::string& pickupTime,
                            const std::string& pickedUpBy,
                            const std::string& status) {
    if (!db_) return false;
    const char* sql = "UPDATE attendance_records SET pickup_time = ?, picked_up_by = ?, status = ? WHERE record_id = ?;";
    sqlite3_stmt* stmt = nullptr;
    if (sqlite3_prepare_v2(db_, sql, -1, &stmt, nullptr) != SQLITE_OK) return false;

    sqlite3_bind_text(stmt, 1, pickupTime.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 2, pickedUpBy.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 3, status.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 4, recordId.c_str(), -1, SQLITE_TRANSIENT);

    bool ok = (sqlite3_step(stmt) == SQLITE_DONE);
    sqlite3_finalize(stmt);
    return ok;
}

std::vector<Child> Database::loadChildren() const {
    std::vector<Child> out;
    if (!db_) return out;

    const char* sql = "SELECT id, name, age, room, notes FROM children ORDER BY id;";
    sqlite3_stmt* stmt = nullptr;
    if (sqlite3_prepare_v2(db_, sql, -1, &stmt, nullptr) != SQLITE_OK) return out;

    while (sqlite3_step(stmt) == SQLITE_ROW) {
        Child c;
        c.id = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 0));
        c.name = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 1));
        c.age = sqlite3_column_int(stmt, 2);
        const unsigned char* room = sqlite3_column_text(stmt, 3);
        const unsigned char* notes = sqlite3_column_text(stmt, 4);
        c.room = room ? reinterpret_cast<const char*>(room) : "";
        c.notes = notes ? reinterpret_cast<const char*>(notes) : "";
        out.push_back(c);
    }
    sqlite3_finalize(stmt);
    return out;
}

std::vector<AttendanceRecord> Database::loadAttendance() const {
    std::vector<AttendanceRecord> out;
    if (!db_) return out;

    const char* sql = "SELECT record_id, child_id, date, drop_off_time, drop_off_by, pickup_time, picked_up_by, status, notes FROM attendance_records;";
    sqlite3_stmt* stmt = nullptr;
    if (sqlite3_prepare_v2(db_, sql, -1, &stmt, nullptr) != SQLITE_OK) return out;

    while (sqlite3_step(stmt) == SQLITE_ROW) {
        AttendanceRecord r;
        r.recordId = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 0));
        r.childId = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 1));
        r.date = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 2));
        r.dropOffTime = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 3));
        r.dropOffBy = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 4));
        const unsigned char* pTime = sqlite3_column_text(stmt, 5);
        const unsigned char* pBy = sqlite3_column_text(stmt, 6);
        r.pickupTime = pTime ? reinterpret_cast<const char*>(pTime) : "";
        r.pickedUpBy = pBy ? reinterpret_cast<const char*>(pBy) : "";
        r.status = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 7));
        const unsigned char* notes = sqlite3_column_text(stmt, 8);
        r.notes = notes ? reinterpret_cast<const char*>(notes) : "";
        out.push_back(r);
    }
    sqlite3_finalize(stmt);
    return out;
}

} // namespace daycare
