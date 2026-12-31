#include "DaycareManager.hpp"

#include <algorithm>
#include <cctype>
#include <ctime>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <sstream>

namespace fs = std::filesystem;

namespace daycare {

namespace {

std::string escapeCsv(const std::string& field) {
    bool needsQuotes = field.find_first_of(",\"\n\r") != std::string::npos;
    if (!needsQuotes) {
        return field;
    }
    std::string out = "\"";
    for (char c : field) {
        if (c == '"') {
            out += "\"\"";
        } else {
            out += c;
        }
    }
    out += "\"";
    return out;
}

std::vector<std::string> parseCsvLine(const std::string& line) {
    std::vector<std::string> fields;
    std::string current;
    bool inQuotes = false;

    for (size_t i = 0; i < line.size(); ++i) {
        char c = line[i];
        if (inQuotes) {
            if (c == '"') {
                if (i + 1 < line.size() && line[i + 1] == '"') {
                    current += '"';
                    ++i;
                } else {
                    inQuotes = false;
                }
            } else {
                current += c;
            }
        } else {
            if (c == '"') {
                inQuotes = true;
            } else if (c == ',') {
                fields.push_back(current);
                current.clear();
            } else {
                current += c;
            }
        }
    }
    fields.push_back(current);
    return fields;
}

std::string joinGuardians(const std::vector<std::string>& guardians) {
    std::string out;
    for (size_t i = 0; i < guardians.size(); ++i) {
        if (i > 0) out += ";";
        out += guardians[i];
    }
    return out;
}

std::vector<std::string> splitGuardians(const std::string& raw) {
    std::vector<std::string> out;
    std::stringstream ss(raw);
    std::string item;
    while (std::getline(ss, item, ';')) {
        size_t start = item.find_first_not_of(" \t\r\n");
        if (start != std::string::npos) {
            size_t end = item.find_last_not_of(" \t\r\n");
            out.push_back(item.substr(start, end - start + 1));
        }
    }
    return out;
}

} // namespace

DaycareManager::DaycareManager(const std::string& dataDir) : dataDir_(dataDir) {}

std::string DaycareManager::toLower(const std::string& s) {
    std::string out = s;
    std::transform(out.begin(), out.end(), out.begin(),
                   [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    return out;
}

std::string DaycareManager::trim(const std::string& s) {
    size_t start = s.find_first_not_of(" \t\r\n");
    if (start == std::string::npos) return "";
    size_t end = s.find_last_not_of(" \t\r\n");
    return s.substr(start, end - start + 1);
}

std::string DaycareManager::getCurrentDate() {
    std::time_t now = std::time(nullptr);
    std::tm tmNow{};
#ifdef _WIN32
    localtime_s(&tmNow, &now);
#else
    localtime_r(&now, &tmNow);
#endif
    std::ostringstream oss;
    oss << std::put_time(&tmNow, "%Y-%m-%d");
    return oss.str();
}

std::string DaycareManager::getCurrentTime() {
    std::time_t now = std::time(nullptr);
    std::tm tmNow{};
#ifdef _WIN32
    localtime_s(&tmNow, &now);
#else
    localtime_r(&now, &tmNow);
#endif
    std::ostringstream oss;
    oss << std::put_time(&tmNow, "%H:%M");
    return oss.str();
}

std::string DaycareManager::generateChildId() const {
    int maxNum = 0;
    for (const auto& c : children_) {
        if (c.id.size() > 2 && c.id[0] == 'C' && c.id[1] == '-') {
            try {
                int num = std::stoi(c.id.substr(2));
                if (num > maxNum) maxNum = num;
            } catch (...) {}
        }
    }
    std::ostringstream oss;
    oss << "C-" << std::setw(4) << std::setfill('0') << (maxNum + 1);
    return oss.str();
}

std::string DaycareManager::generateRecordId() const {
    int maxNum = 0;
    for (const auto& r : records_) {
        if (r.recordId.size() > 2 && r.recordId[0] == 'R' && r.recordId[1] == '-') {
            try {
                int num = std::stoi(r.recordId.substr(2));
                if (num > maxNum) maxNum = num;
            } catch (...) {}
        }
    }
    std::ostringstream oss;
    oss << "R-" << std::setw(5) << std::setfill('0') << (maxNum + 1);
    return oss.str();
}

bool DaycareManager::loadData() {
    children_.clear();
    records_.clear();

    std::error_code ec;
    fs::create_directories(dataDir_, ec);

    std::string childrenPath = (fs::path(dataDir_) / "children.csv").string();
    std::ifstream cFile(childrenPath);
    if (cFile.is_open()) {
        std::string line;
        bool isHeader = true;
        while (std::getline(cFile, line)) {
            if (isHeader) {
                isHeader = false;
                continue;
            }
            if (trim(line).empty()) continue;
            auto cols = parseCsvLine(line);
            if (cols.size() >= 6) {
                Child c;
                c.id = cols[0];
                c.name = cols[1];
                try {
                    c.age = std::stoi(cols[2]);
                } catch (...) {
                    c.age = 0;
                }
                c.room = cols[3];
                c.authorizedGuardians = splitGuardians(cols[4]);
                c.emergencyContact = cols[5];
                if (cols.size() >= 7) c.notes = cols[6];
                children_.push_back(c);
            }
        }
    }

    std::string recordsPath = (fs::path(dataDir_) / "attendance.csv").string();
    std::ifstream rFile(recordsPath);
    if (rFile.is_open()) {
        std::string line;
        bool isHeader = true;
        while (std::getline(rFile, line)) {
            if (isHeader) {
                isHeader = false;
                continue;
            }
            if (trim(line).empty()) continue;
            auto cols = parseCsvLine(line);
            if (cols.size() >= 8) {
                AttendanceRecord r;
                r.recordId = cols[0];
                r.childId = cols[1];
                r.date = cols[2];
                r.dropOffTime = cols[3];
                r.dropOffBy = cols[4];
                r.pickupTime = cols[5];
                r.pickedUpBy = cols[6];
                r.status = cols[7];
                if (cols.size() >= 9) r.notes = cols[8];
                records_.push_back(r);
            }
        }
    }

    return true;
}

bool DaycareManager::saveData() const {
    std::error_code ec;
    fs::create_directories(dataDir_, ec);

    std::string childrenPath = (fs::path(dataDir_) / "children.csv").string();
    std::ofstream cFile(childrenPath, std::ios::trunc);
    if (!cFile.is_open()) return false;

    cFile << "id,name,age,room,authorized_guardians,emergency_contact,notes\n";
    for (const auto& c : children_) {
        cFile << escapeCsv(c.id) << ","
              << escapeCsv(c.name) << ","
              << c.age << ","
              << escapeCsv(c.room) << ","
              << escapeCsv(joinGuardians(c.authorizedGuardians)) << ","
              << escapeCsv(c.emergencyContact) << ","
              << escapeCsv(c.notes) << "\n";
    }

    std::string recordsPath = (fs::path(dataDir_) / "attendance.csv").string();
    std::ofstream rFile(recordsPath, std::ios::trunc);
    if (!rFile.is_open()) return false;

    rFile << "record_id,child_id,date,drop_off_time,drop_off_by,pickup_time,picked_up_by,status,notes\n";
    for (const auto& r : records_) {
        rFile << escapeCsv(r.recordId) << ","
              << escapeCsv(r.childId) << ","
              << escapeCsv(r.date) << ","
              << escapeCsv(r.dropOffTime) << ","
              << escapeCsv(r.dropOffBy) << ","
              << escapeCsv(r.pickupTime) << ","
              << escapeCsv(r.pickedUpBy) << ","
              << escapeCsv(r.status) << ","
              << escapeCsv(r.notes) << "\n";
    }

    return true;
}

std::string DaycareManager::registerChild(const std::string& name,
                                          int age,
                                          const std::string& room,
                                          const std::vector<std::string>& authorizedGuardians,
                                          const std::string& emergencyContact,
                                          const std::string& notes) {
    Child c;
    c.id = generateChildId();
    c.name = trim(name);
    c.age = age;
    c.room = trim(room);
    for (const auto& g : authorizedGuardians) {
        std::string cleaned = trim(g);
        if (!cleaned.empty()) {
            c.authorizedGuardians.push_back(cleaned);
        }
    }
    c.emergencyContact = trim(emergencyContact);
    c.notes = trim(notes);

    children_.push_back(c);
    saveData();
    return c.id;
}

std::optional<Child> DaycareManager::findChildById(const std::string& childId) const {
    std::string target = toLower(trim(childId));
    for (const auto& c : children_) {
        if (toLower(c.id) == target) {
            return c;
        }
    }
    return std::nullopt;
}

std::vector<Child> DaycareManager::searchChildrenByName(const std::string& query) const {
    std::vector<Child> results;
    std::string q = toLower(trim(query));
    for (const auto& c : children_) {
        if (toLower(c.name).find(q) != std::string::npos) {
            results.push_back(c);
        }
    }
    return results;
}

bool DaycareManager::isGuardianAuthorized(const std::string& childId, const std::string& guardianName) const {
    auto childOpt = findChildById(childId);
    if (!childOpt.has_value()) return false;
    std::string target = toLower(trim(guardianName));
    for (const auto& g : childOpt->authorizedGuardians) {
        if (toLower(g) == target) {
            return true;
        }
    }
    return false;
}

bool DaycareManager::recordDropOff(const std::string& childId,
                                   const std::string& date,
                                   const std::string& time,
                                   const std::string& droppedOffBy,
                                   const std::string& notes,
                                   std::string& outError) {
    auto childOpt = findChildById(childId);
    if (!childOpt.has_value()) {
        outError = "Child ID not found: " + childId;
        return false;
    }

    for (const auto& r : records_) {
        if (toLower(r.childId) == toLower(childOpt->id) && r.date == date && r.status == "Checked In") {
            outError = childOpt->name + " is already checked in on " + date + " (since " + r.dropOffTime + ").";
            return false;
        }
    }

    AttendanceRecord rec;
    rec.recordId = generateRecordId();
    rec.childId = childOpt->id;
    rec.date = date;
    rec.dropOffTime = time;
    rec.dropOffBy = trim(droppedOffBy);
    rec.pickupTime = "";
    rec.pickedUpBy = "";
    rec.status = "Checked In";
    rec.notes = trim(notes);

    records_.push_back(rec);
    saveData();
    return true;
}

bool DaycareManager::recordPickup(const std::string& childId,
                                  const std::string& date,
                                  const std::string& time,
                                  const std::string& pickedUpBy,
                                  const std::string& notes,
                                  std::string& outError) {
    auto childOpt = findChildById(childId);
    if (!childOpt.has_value()) {
        outError = "Child ID not found: " + childId;
        return false;
    }

    if (!isGuardianAuthorized(childOpt->id, pickedUpBy)) {
        outError = "SECURITY ALERT: '" + trim(pickedUpBy) + "' is NOT on the authorized guardian list for " + childOpt->name + ".";
        return false;
    }

    for (auto it = records_.rbegin(); it != records_.rend(); ++it) {
        if (toLower(it->childId) == toLower(childOpt->id) && it->date == date && it->status == "Checked In") {
            it->pickupTime = time;
            it->pickedUpBy = trim(pickedUpBy);
            it->status = "Checked Out";
            if (!trim(notes).empty()) {
                if (!it->notes.empty()) it->notes += " | ";
                it->notes += "Pickup: " + trim(notes);
            }
            saveData();
            return true;
        }
    }

    outError = childOpt->name + " has no active check-in record on " + date + ".";
    return false;
}

std::vector<AttendanceRecord> DaycareManager::getRecordsForDate(const std::string& date) const {
    std::vector<AttendanceRecord> out;
    for (const auto& r : records_) {
        if (r.date == date) {
            out.push_back(r);
        }
    }
    return out;
}

std::vector<AttendanceRecord> DaycareManager::getCurrentlyCheckedIn(const std::string& date) const {
    std::vector<AttendanceRecord> out;
    for (const auto& r : records_) {
        if (r.date == date && r.status == "Checked In") {
            out.push_back(r);
        }
    }
    return out;
}

std::vector<AttendanceRecord> DaycareManager::getChildHistory(const std::string& childId) const {
    std::vector<AttendanceRecord> out;
    std::string target = toLower(trim(childId));
    for (const auto& r : records_) {
        if (toLower(r.childId) == target) {
            out.push_back(r);
        }
    }
    return out;
}

} // namespace daycare
