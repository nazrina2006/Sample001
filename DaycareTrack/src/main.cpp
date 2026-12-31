#include "DaycareManager.hpp"

#include <iomanip>
#include <iostream>
#include <limits>
#include <sstream>
#include <string>
#include <vector>

using namespace daycare;

namespace {

std::string promptLine(const std::string& label) {
    std::cout << label;
    std::string line;
    std::getline(std::cin, line);
    return line;
}

std::string promptWithDefault(const std::string& label, const std::string& defaultVal) {
    std::cout << label << " [" << defaultVal << "]: ";
    std::string line;
    std::getline(std::cin, line);
    if (line.empty()) return defaultVal;
    return line;
}

int promptInt(const std::string& label) {
    while (true) {
        std::cout << label;
        std::string line;
        std::getline(std::cin, line);
        try {
            return std::stoi(line);
        } catch (...) {
            std::cout << "Invalid number. Please try again.\n";
        }
    }
}

std::vector<std::string> splitCommaList(const std::string& raw) {
    std::vector<std::string> out;
    std::stringstream ss(raw);
    std::string item;
    while (std::getline(ss, item, ',')) {
        size_t start = item.find_first_not_of(" \t\r\n");
        if (start != std::string::npos) {
            size_t end = item.find_last_not_of(" \t\r\n");
            out.push_back(item.substr(start, end - start + 1));
        }
    }
    return out;
}

void printBanner() {
    std::cout << "\n========================================\n";
    std::cout << "      DaycareTrack - Attendance CLI     \n";
    std::cout << "========================================\n";
}

void printMenu() {
    std::cout << "\n1. Register New Child\n"
              << "2. Record Drop-Off (Check-In)\n"
              << "3. Record Pickup (Check-Out)\n"
              << "4. View Currently Checked-In Children\n"
              << "5. View Daily Attendance Log\n"
              << "6. Search Child & View History\n"
              << "7. List All Registered Children\n"
              << "0. Exit\n"
              << "Select an option: ";
}

void handleRegisterChild(DaycareManager& mgr) {
    std::cout << "\n--- Register New Child ---\n";
    std::string name = promptLine("Child's Full Name: ");
    if (name.empty()) {
        std::cout << "Registration cancelled: name cannot be empty.\n";
        return;
    }
    int age = promptInt("Age (years): ");
    std::string room = promptLine("Assigned Room (e.g., Toddlers, Pre-K): ");
    std::string guardiansRaw = promptLine("Authorized Guardians (comma-separated): ");
    auto guardians = splitCommaList(guardiansRaw);
    if (guardians.empty()) {
        std::cout << "Warning: No authorized guardians entered.\n";
    }
    std::string emergency = promptLine("Emergency Contact (Name & Phone): ");
    std::string notes = promptLine("Medical/Allergy Notes (optional): ");

    std::string id = mgr.registerChild(name, age, room, guardians, emergency, notes);
    std::cout << "Registered successfully! Assigned Child ID: " << id << "\n";
}

void handleDropOff(DaycareManager& mgr) {
    std::cout << "\n--- Record Drop-Off ---\n";
    std::string childId = promptLine("Child ID (e.g., C-0001): ");
    auto childOpt = mgr.findChildById(childId);
    if (!childOpt.has_value()) {
        std::cout << "Child ID '" << childId << "' not found.\n";
        return;
    }
    std::cout << "Child: " << childOpt->name << " (Room: " << childOpt->room << ")\n";

    std::string date = promptWithDefault("Date (YYYY-MM-DD)", DaycareManager::getCurrentDate());
    std::string time = promptWithDefault("Drop-off Time (HH:MM)", DaycareManager::getCurrentTime());
    std::string droppedOffBy = promptLine("Dropped Off By: ");
    std::string notes = promptLine("Notes (optional): ");

    std::string err;
    if (mgr.recordDropOff(childOpt->id, date, time, droppedOffBy, notes, err)) {
        std::cout << "Drop-off recorded for " << childOpt->name << " at " << time << ".\n";
    } else {
        std::cout << "Error: " << err << "\n";
    }
}

void handlePickup(DaycareManager& mgr) {
    std::cout << "\n--- Record Pickup ---\n";
    std::string childId = promptLine("Child ID (e.g., C-0001): ");
    auto childOpt = mgr.findChildById(childId);
    if (!childOpt.has_value()) {
        std::cout << "Child ID '" << childId << "' not found.\n";
        return;
    }
    std::cout << "Child: " << childOpt->name << "\n";
    std::cout << "Authorized Guardians: ";
    for (size_t i = 0; i < childOpt->authorizedGuardians.size(); ++i) {
        if (i > 0) std::cout << ", ";
        std::cout << childOpt->authorizedGuardians[i];
    }
    std::cout << "\n";

    std::string date = promptWithDefault("Date (YYYY-MM-DD)", DaycareManager::getCurrentDate());
    std::string time = promptWithDefault("Pickup Time (HH:MM)", DaycareManager::getCurrentTime());
    std::string pickedUpBy = promptLine("Picked Up By: ");
    std::string notes = promptLine("Notes (optional): ");

    std::string err;
    if (mgr.recordPickup(childOpt->id, date, time, pickedUpBy, notes, err)) {
        std::cout << "Pickup recorded for " << childOpt->name << " at " << time << ".\n";
    } else {
        std::cout << "Error: " << err << "\n";
    }
}

void printRecordsTable(const DaycareManager& mgr, const std::vector<AttendanceRecord>& recs) {
    if (recs.empty()) {
        std::cout << "No records found.\n";
        return;
    }
    std::cout << std::left
              << std::setw(9) << "RecID"
              << std::setw(8) << "ChildID"
              << std::setw(20) << "Child Name"
              << std::setw(12) << "Date"
              << std::setw(8) << "In"
              << std::setw(8) << "Out"
              << std::setw(13) << "Status"
              << "Drop-Off / Pickup By\n";
    std::cout << std::string(95, '-') << "\n";

    for (const auto& r : recs) {
        auto c = mgr.findChildById(r.childId);
        std::string cName = c.has_value() ? c->name : "Unknown";
        if (cName.size() > 18) cName = cName.substr(0, 17) + ".";

        std::string byInfo = r.dropOffBy;
        if (!r.pickedUpBy.empty()) {
            byInfo += " / " + r.pickedUpBy;
        }

        std::cout << std::left
                  << std::setw(9) << r.recordId
                  << std::setw(8) << r.childId
                  << std::setw(20) << cName
                  << std::setw(12) << r.date
                  << std::setw(8) << r.dropOffTime
                  << std::setw(8) << (r.pickupTime.empty() ? "-" : r.pickupTime)
                  << std::setw(13) << r.status
                  << byInfo << "\n";
    }
}

void handleViewCheckedIn(const DaycareManager& mgr) {
    std::string date = promptWithDefault("Date (YYYY-MM-DD)", DaycareManager::getCurrentDate());
    std::cout << "\n--- Currently Checked-In (" << date << ") ---\n";
    auto recs = mgr.getCurrentlyCheckedIn(date);
    printRecordsTable(mgr, recs);
    std::cout << "Total checked in: " << recs.size() << "\n";
}

void handleViewDailyLog(const DaycareManager& mgr) {
    std::string date = promptWithDefault("Date (YYYY-MM-DD)", DaycareManager::getCurrentDate());
    std::cout << "\n--- Daily Attendance Log (" << date << ") ---\n";
    auto recs = mgr.getRecordsForDate(date);
    printRecordsTable(mgr, recs);
}

void handleSearchChild(const DaycareManager& mgr) {
    std::string query = promptLine("Enter child name (or part of name): ");
    auto matches = mgr.searchChildrenByName(query);
    if (matches.empty()) {
        std::cout << "No children matched '" << query << "'.\n";
        return;
    }
    for (const auto& c : matches) {
        std::cout << "\n[" << c.id << "] " << c.name << " | Age: " << c.age
                  << " | Room: " << c.room << " | Emergency: " << c.emergencyContact << "\n";
        auto hist = mgr.getChildHistory(c.id);
        printRecordsTable(mgr, hist);
    }
}

void handleListChildren(const DaycareManager& mgr) {
    const auto& all = mgr.getAllChildren();
    std::cout << "\n--- Registered Children (" << all.size() << ") ---\n";
    if (all.empty()) {
        std::cout << "No children registered yet.\n";
        return;
    }
    std::cout << std::left
              << std::setw(8) << "ID"
              << std::setw(22) << "Name"
              << std::setw(5) << "Age"
              << std::setw(14) << "Room"
              << "Emergency Contact\n";
    std::cout << std::string(70, '-') << "\n";
    for (const auto& c : all) {
        std::cout << std::left
                  << std::setw(8) << c.id
                  << std::setw(22) << c.name
                  << std::setw(5) << c.age
                  << std::setw(14) << c.room
                  << c.emergencyContact << "\n";
    }
}

} // namespace

int main() {
    DaycareManager mgr("data");
    mgr.loadData();

    printBanner();

    while (true) {
        printMenu();
        std::string choiceStr;
        std::getline(std::cin, choiceStr);
        if (choiceStr.empty()) continue;

        int choice = -1;
        try {
            choice = std::stoi(choiceStr);
        } catch (...) {
            std::cout << "Invalid option. Please enter a number.\n";
            continue;
        }

        switch (choice) {
            case 1: handleRegisterChild(mgr); break;
            case 2: handleDropOff(mgr); break;
            case 3: handlePickup(mgr); break;
            case 4: handleViewCheckedIn(mgr); break;
            case 5: handleViewDailyLog(mgr); break;
            case 6: handleSearchChild(mgr); break;
            case 7: handleListChildren(mgr); break;
            case 0:
                std::cout << "Goodbye!\n";
                return 0;
            default:
                std::cout << "Unknown option. Please try again.\n";
                break;
        }
    }
}
