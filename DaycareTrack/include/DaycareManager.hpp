#pragma once

#include "Models.hpp"
#include <optional>
#include <string>
#include <vector>

namespace daycare {

class DaycareManager {
public:
    explicit DaycareManager(const std::string& dataDir);

    bool loadData();
    bool saveData() const;

    // Child management
    std::string registerChild(const std::string& name,
                              int age,
                              const std::string& room,
                              const std::vector<std::string>& authorizedGuardians,
                              const std::string& emergencyContact,
                              const std::string& notes = "");
    std::optional<Child> findChildById(const std::string& childId) const;
    std::vector<Child> searchChildrenByName(const std::string& query) const;
    const std::vector<Child>& getAllChildren() const { return children_; }
    bool isGuardianAuthorized(const std::string& childId, const std::string& guardianName) const;

    // Drop-off and Pickup
    bool recordDropOff(const std::string& childId,
                       const std::string& date,
                       const std::string& time,
                       const std::string& droppedOffBy,
                       const std::string& notes,
                       std::string& outError);

    bool recordPickup(const std::string& childId,
                      const std::string& date,
                      const std::string& time,
                      const std::string& pickedUpBy,
                      const std::string& notes,
                      std::string& outError);

    // Queries & Reports
    std::vector<AttendanceRecord> getRecordsForDate(const std::string& date) const;
    std::vector<AttendanceRecord> getCurrentlyCheckedIn(const std::string& date) const;
    std::vector<AttendanceRecord> getChildHistory(const std::string& childId) const;

    static std::string getCurrentDate();
    static std::string getCurrentTime();

private:
    std::string dataDir_;
    std::vector<Child> children_;
    std::vector<AttendanceRecord> records_;

    std::string generateChildId() const;
    std::string generateRecordId() const;
    static std::string toLower(const std::string& s);
    static std::string trim(const std::string& s);
};

} // namespace daycare
