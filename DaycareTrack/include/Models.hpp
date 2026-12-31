#pragma once

#include <string>
#include <vector>

namespace daycare {

struct Child {
    std::string id;
    std::string name;
    int age = 0;
    std::string room;
    std::vector<std::string> authorizedGuardians;
    std::string emergencyContact;
    std::string notes;
};

struct AttendanceRecord {
    std::string recordId;
    std::string childId;
    std::string date;          // YYYY-MM-DD
    std::string dropOffTime;   // HH:MM
    std::string dropOffBy;
    std::string pickupTime;    // HH:MM (empty if still checked in)
    std::string pickedUpBy;
    std::string status;        // "Checked In" or "Checked Out"
    std::string notes;
};

} // namespace daycare
