#pragma once

#include "Globals.h"
#include "CustomerPortal.h"

void showRegulatoryComplaints(bool pendingOnly) {
    clearScreen();
    cout << colorCyan(pendingOnly ? "\n--- PENDING COMPLAINTS ---" : "\n--- ALL COMPLAINTS ---") << "\n";

    bool hasComplaints = false;
    for (const auto& complaint : complaintDatabase) {
        if (pendingOnly && complaint.status != "Pending") continue;
        if (hasComplaints) cout << "---------------------------------------------\n";
        displayComplaintDetails(complaint);
        hasComplaints = true;
    }

    if (!hasComplaints) {
        cout << (pendingOnly ? "No pending complaints found.\n" : "No complaints found.\n");
    }
}

void updateComplaintStatus() {
    clearScreen();
    cout << colorCyan("\n--- PENDING COMPLAINTS ---") << "\n";
    cout << left << setw(16) << "COMPLAINT ID" << setw(16) << "PHARMACY ID"
         << setw(32) << "PHARMACY NAME" << "STATUS\n";
    cout << "--------------------------------------------------------------------------\n";

    bool hasPendingComplaints = false;
    for (const auto& complaint : complaintDatabase) {
        if (complaint.status != "Pending") continue;

        string pharmacyName;
        for (const auto& pharmacy : pharmacyInfoDatabase) {
            if (pharmacy.pharmacyId == complaint.pharmacyId) {
                pharmacyName = pharmacy.pharmacyName;
                break;
            }
        }

        cout << left << setw(16) << complaint.complaintId << setw(16) << complaint.pharmacyId
             << setw(32) << pharmacyName << colorYellow("Pending") << "\n";
        hasPendingComplaints = true;
    }

    if (!hasPendingComplaints) {
        cout << "No pending complaints found.\n";
        pauseScreen();
        return;
    }

    cout << "Enter Complaint ID to view full details (0 to Back): ";
    string complaintId;
    cin >> complaintId;
    if (complaintId == "0") return;
    complaintId = trim(complaintId);

    for (auto& complaint : complaintDatabase) {
        if (complaint.complaintId != complaintId) continue;
        if (complaint.status != "Pending") {
            cout << colorRed("\n[ERROR] Complaint is not currently pending.") << "\n";
            pauseScreen();
            return;
        }

        clearScreen();
        cout << colorCyan("\n--- RESOLVE / UPDATE COMPLAINT STATUS ---") << "\n";
        cout << "\n";
        cout << "Complaint ID   : " << complaint.complaintId << "\n";
        cout << "Pharmacy ID    : " << complaint.pharmacyId << "\n";
        cout << "Customer Name  : " << complaint.customerName << "\n";
        cout << "Contact        : " << complaint.customerContact << "\n";
        cout << "Issue Type     : " << complaint.issueType << "\n";
        cout << "Date           : " << complaint.date << "\n";
        cout << "Description    : " << complaint.description << "\n";
        cout << "Current Status : " << getComplaintStatusColor(complaint.status) << "\n";
        cout << "\n1. Resolved\n2. Dismissed\n0. Cancel\nChoose Action: ";
        int statusChoice;
        statusChoice = getSafeInt();
        if (statusChoice == 0) return;
        if (statusChoice != 1 && statusChoice != 2) {
            cout << colorRed("\n[ERROR] Invalid status selection.") << "\n";
            pauseScreen();
            return;
        }

        complaint.status = (statusChoice == 1) ? "Resolved" : "Dismissed";
        cin.ignore(numeric_limits<streamsize>::max(), '\n');
        cout << "Enter Admin Remarks: ";
        getline(cin, complaint.adminRemarks);
        complaint.adminRemarks = trim(complaint.adminRemarks);
        saveDataToFiles();
        cout << colorGreen("\n[SUCCESS] Complaint status updated and saved.") << "\n";
        pauseScreen();
        return;
    }

    cout << colorRed("\n[ERROR] Complaint ID not found.") << "\n";
    pauseScreen();
}

void showPharmacyComplaintSummaryReport() {
    clearScreen();
    cout << colorCyan("\n--- PHARMACY COMPLAINT SUMMARY REPORT ---") << "\n";
    cout << left << setw(18) << "Pharmacy ID" << setw(34) << "Pharmacy Name"
         << right << setw(8) << "Total" << setw(18) << "True"
         << setw(20) << "False" << setw(12) << "Pending\n";
    cout << "-------------------------------------------------------------------------------------------------------------\n";

    bool hasComplaints = false;
    for (const auto& pharmacy : pharmacyInfoDatabase) {
        int total = 0;
        int resolved = 0;
        int dismissed = 0;
        int pending = 0;
        for (const auto& complaint : complaintDatabase) {
            if (complaint.pharmacyId != pharmacy.pharmacyId) continue;
            ++total;
            if (complaint.status == "Resolved") ++resolved;
            else if (complaint.status == "Dismissed") ++dismissed;
            else if (complaint.status == "Pending") ++pending;
        }

        if (total == 0) continue;
        hasComplaints = true;
        cout << left << setw(18) << pharmacy.pharmacyId << setw(32) << pharmacy.pharmacyName
             << right << setw(8) << total
             << setw(18) << resolved << setw(20) << dismissed << setw(10) << pending
             << "\n";
    }

    if (!hasComplaints) {
        cout << "[INFO] No complaints have been filed against any pharmacy yet.\n";
    }
}

void regulatoryAuthorityPortal() {
    clearScreen();
    cout << "\n>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>\n";
    cout << colorCyan("       REGULATORY AUTHORITY LOGIN           ") << "\n";
    cout << "---------------------------------------------\n";
    string user, pass;
    cout << "Enter Username (0 to Cancel): ";
    cin >> user;
    if (user == "0") return;
    cout << "Enter Password (0 to Cancel): ";
    cin >> pass;
    if (pass == "0") return;

    user = trim(user);
    pass = trim(pass);
    bool authenticated = false;
    for (const auto& account : allUsers) {
        if (account.role == "REGULATOR" &&
            account.username == user && account.password == pass) {
            currentUser = account;
            isLoggedIn = true;
            authenticated = true;
            break;
        }
    }
    if (!authenticated) {
        cout << colorRed("\n[ERROR] Invalid Regulatory Authority username or password.") << "\n";
        pauseScreen();
        return;
    }

    cout << colorGreen("\n[SUCCESS] Regulatory Authority login successful.") << "\n";
    pauseScreen();
    while (isLoggedIn) {
        clearScreen();
        cout << "\n>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>\n";
        cout << colorCyan("       REGULATORY AUTHORITY DASHBOARD       ") << "\n";
        cout << "---------------------------------------------\n";
        cout << "1. View All Complaints\n"
             << "2. Resolve / Update Complaint Status\n"
             << "3. Pharmacy Complaint Summary Report\n"
             << "0. Logout\nEnter Choice (0-3): ";

        int choice;
        choice = getSafeInt();
        if (choice == 1) { showRegulatoryComplaints(false); pauseScreen(); }
        else if (choice == 2) { updateComplaintStatus(); }
        else if (choice == 3) { showPharmacyComplaintSummaryReport(); pauseScreen(); }
        else if (choice == 0) { isLoggedIn = false; break; }
    }
}

