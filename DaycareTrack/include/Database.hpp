#pragma once

#include "Models.hpp"
#include <sqlite3.h>
#include <string>
#include <vector>

namespace daycare {

class Database {
public:
    explicit Database(const std::string& dbPath);
    ~Database();

    Database(const Database&) = delete;
    Database& operator=(const Database&) = delete;

    bool open();
    void close();
    bool initializeSchema();

    bool insertChild(const Child& child,
                     const std::string& dob,
                     const std::string& parentName,
                     const std::string& parentContact,
                     const std::string& address);

    bool insertAuthorisedPerson(const std::string& childId,
                                const std::string& name,
                                const std::string& relationship,
                                const std::string& contact);

    bool insertAttendance(const AttendanceRecord& record);
    bool updatePickup(const std::string& recordId,
                      const std::string& pickupTime,
                      const std::string& pickedUpBy,
                      const std::string& status);

    std::vector<Child> loadChildren() const;
    std::vector<AttendanceRecord> loadAttendance() const;

private:
    std::string dbPath_;
    sqlite3* db_ = nullptr;

    bool execute(const std::string& sql) const;
};

} // namespace daycare
