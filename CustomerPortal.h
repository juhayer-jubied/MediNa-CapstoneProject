#pragma once

#include "Globals.h"

// customer portal

void findPharmaciesNearMe() {
    clearScreen();
    cout << "\n" << colorCyan("--- PHARMACY NEAR ME (SEARCH PORTAL) ---") << "\n\n";
    cout << "Available Areas:\n  1. Daffodil\n  2. Mirpur\n  3. Uttara\n  4. Show All\n  0. Back\nSelect Choice: ";

    int choice;
    choice = getSafeInt();
    if (choice == 0) return;
    if (choice < 1 || choice > 4) return;

    string areaTitle = (choice == 1) ? "Daffodil" : (choice == 2) ? "Mirpur" : (choice == 3) ? "Uttara" : "Show All";

    vector<PharmacyDetails> matchedPharmacies;
    for (const auto& pharm : pharmacyInfoDatabase) {
        if (choice == 4 || pharm.areaLocation == areaTitle) {
            matchedPharmacies.push_back(pharm);
        }
    }

    clearScreen();
    cout << "\n" << colorCyan("--- PHARMACY NEAR ME : " + areaTitle + " ---") << "\n\n";
    for (size_t i = 0; i < matchedPharmacies.size(); i++) {
        cout << i + 1 << ". " << matchedPharmacies[i].pharmacyName
             << " (" << matchedPharmacies[i].pharmacyId << ")\n";
    }
    cout << "0. Back\nEnter Pharmacy Number to View Full Details (0 to Back): ";

    int pharmChoice;
    pharmChoice = getSafeInt();
    if (pharmChoice == 0) return;
    if (pharmChoice < 1 || static_cast<size_t>(pharmChoice) > matchedPharmacies.size()) return;

    clearScreen();
    cout << "\n" << colorCyan("--- PHARMACY PROFILE & STAFF DETAILS (" + matchedPharmacies[pharmChoice - 1].pharmacyName + ") ---") << "\n\n";
    printPharmacyProfile(matchedPharmacies[pharmChoice - 1]);
}

void showPharmacyStaffInfo() {
    clearScreen();
    cout << colorCyan("\n--- PHARMACY PROFILE & STAFF DETAILS ---") << "\n";
    string pId;
    cout << "\nEnter Pharmacy ID to View Details (0 to Cancel): ";
    cin >> pId;
    if (pId == "0") return; 
    clearScreen();
    cout << "\n" << colorCyan("--- PHARMACY PROFILE & STAFF DETAILS ---") << "\n\n";

    bool found = false;
    for (const auto& pharm : pharmacyInfoDatabase) {
        if (pharm.pharmacyId == pId) {
            found = true;
            printPharmacyProfile(pharm);
            break;
        }
    }
    if (!found) cout << colorYellow("\n[INFO] Pharmacy ID not found.\n");
}

void verifyMedicineByBatch() {
    clearScreen();
    cout << colorCyan("\n--- VERIFY MEDICINE AUTHENTICITY & EXPIRY ---") << "\n";
    string pharmacyId, batch;
    cout << "\nSelect Target Pharmacy ID (0 to Cancel): ";
    cin >> pharmacyId;
    if (pharmacyId == "0") return; 

    cout << "Enter Medicine Batch Number (0 to Cancel): ";
    cin >> batch;
    if (batch == "0") return; 

    bool found = false;
    ProductionRecord matchedRecord;

    for (const auto& prod : productionDatabase) {
        if (prod.batchNumber == batch) {
            found = true;
            matchedRecord = prod;
            break;
        }
    }

    if (!found) {
        cout << colorRed("\n[ALERT / WARNING] Invalid Batch Number! The medicine is not genuine!") << "\n";
        return;
    }

    int received = getTotalSuppliedToPharmacy(batch, pharmacyId);
    int sold = getTotalSoldByPharmacy(batch, pharmacyId);
    int remainingStock = received - sold;

    cout << colorCyan("\n>>>>>>>>>>>>>>>> VERIFIED DRUG INFO <<<<<<<<<<<<<<<<") << "\n";
    if (isExpired(matchedRecord.expDate)) {
        cout << "Status         : " << colorRed("[EXPIRED MEDICINE - DO NOT BUY!]") << "\n";
    } else {
        cout << "Status         : " << colorGreen("[AUTHENTIC & VERIFIED MEDICINE]") << "\n";
    }
    cout << "Batch Number   : " << matchedRecord.batchNumber << "\n";
    cout << "Manufacturer   : " << matchedRecord.companyName << "\n";
    cout << "Drug Group     : " << matchedRecord.drugGroup << "\n";
    cout << "Unit Price     : " << fixed << setprecision(2) << matchedRecord.unitPrice << " BDT / pcs\n";
    cout << "Production Date: " << matchedRecord.prodDate << "\n";
    cout << "Expiry Date    : " << matchedRecord.expDate << "\n";
    cout << "----------------------------------------------------\n";
    cout << colorCyan("PHARMACY LIVE INVENTORY STATUS (Pharmacy ID: " + pharmacyId + "):") << "\n";
    cout << " -> Total Supplied to Store : " << received << " pcs\n";
    cout << " -> Total Sold by Store     : " << sold << " pcs\n";
    cout << " -> CURRENT REMAINING STOCK : >>> " << remainingStock << " pcs <<<\n";
    cout << "====================================================\n";
}

void searchMedicineByGroup() {
    clearScreen();
    cout << colorCyan("\n--- SEARCH MEDICINE STOCK BY GROUP ---") << "\n";
    cout << colorCyan("\nSelect Drug Group:") << "\n";
    for (int i = 0; i < 4; i++) cout << "  " << i + 1 << ". " << DRUG_GROUPS[i] << "\n";
    cout << "  0. Back\nEnter Choice: ";

    int groupChoice;
    groupChoice = getSafeInt();
    if (groupChoice < 1 || groupChoice > 4) return;

    string selectedGroup = DRUG_GROUPS[groupChoice - 1];
    cout << "\n---------------------------------------------------------------------------------------------------------\n";
    cout << left << setw(14) << "PHARMACY ID" << setw(24) << "PHARMACY NAME" << setw(26) << "BATCH NUMBER" << setw(18) << "COMPANY NAME" << setw(14) << "PRICE (BDT)" << "STOCK\n";
    cout << "---------------------------------------------------------------------------------------------------------\n";

    bool foundAny = false;
    vector<const PharmacyDetails*> pharmaciesWithStock;
    for (const auto& prod : productionDatabase) {
        if (prod.drugGroup == selectedGroup && !isExpired(prod.expDate)) {
            for (const auto& pharm : pharmacyInfoDatabase) {
                int rec = getTotalSuppliedToPharmacy(prod.batchNumber, pharm.pharmacyId);
                int sold = getTotalSoldByPharmacy(prod.batchNumber, pharm.pharmacyId);
                int avail = rec - sold;

                if (avail > 0) {
                    foundAny = true;
                    cout << left << setw(14) << pharm.pharmacyId << setw(24) << pharm.pharmacyName << setw(26) << prod.batchNumber << setw(18) << prod.companyName << setw(14) << fixed << setprecision(2) << prod.unitPrice << avail << " pcs\n";

                    bool alreadyAdded = false;
                    for (const auto* matchedPharmacy : pharmaciesWithStock) {
                        if (matchedPharmacy->pharmacyId == pharm.pharmacyId) {
                            alreadyAdded = true;
                            break;
                        }
                    }
                    if (!alreadyAdded) pharmaciesWithStock.push_back(&pharm);
                }
            }
        }
    }
    if (!foundAny) cout << colorYellow(" [INFO] No active stock available for this group.") << "\n";
    cout << "---------------------------------------------------------------------------------------------------------\n";

    if (foundAny) {
        char viewProfiles;
        cout << "Would you like to view profiles of pharmacies with this medicine? (Y/N): ";
        cin >> viewProfiles;
        if (toupper(static_cast<unsigned char>(viewProfiles)) == 'Y') {
            for (const auto* pharmacy : pharmaciesWithStock) {
                printPharmacyProfile(*pharmacy);
            }
        }
    }
}

void filePharmacyComplaint() {
    clearScreen();
    cout << colorCyan("\n--- FILE A COMPLAINT ---") << "\n";
    string pharmacyId;
    cout << "Enter Pharmacy ID: ";
    getline(cin >> ws, pharmacyId);
    pharmacyId = trim(pharmacyId);

    bool pharmacyExists = false;
    for (const auto& pharmacy : pharmacyInfoDatabase) {
        if (pharmacy.pharmacyId == pharmacyId) {
            pharmacyExists = true;
            break;
        }
    }
    if (!pharmacyExists) {
        cout << colorRed("\n[ERROR] Pharmacy ID not found.") << "\n";
        return;
    }

    Complaint newComplaint;
    newComplaint.pharmacyId = pharmacyId;
    newComplaint.status = "Pending";
    newComplaint.adminRemarks = "Under Review";

    int nextComplaintNumber = 1;
    bool complaintIdInUse = true;
    while (complaintIdInUse) {
        ostringstream complaintIdStream;
        complaintIdStream << "CPM" << setw(3) << setfill('0') << nextComplaintNumber;
        newComplaint.complaintId = complaintIdStream.str();

        complaintIdInUse = false;
        for (const auto& complaint : complaintDatabase) {
            if (complaint.complaintId == newComplaint.complaintId) {
                complaintIdInUse = true;
                ++nextComplaintNumber;
                break;
            }
        }
    }

    while (true) {
        cout << "Enter Your Name: ";
        getline(cin, newComplaint.customerName);
        newComplaint.customerName = trim(newComplaint.customerName);
        if (isValidName(newComplaint.customerName)) break;
        cout << colorRed("[ERROR] Name may contain only letters, spaces, and dots.") << "\n";
    }

    string userDigits;
    while (true) {
        cout << "Enter Your Contact Number: +880 ";
        getline(cin, userDigits);
        if (isValidBD10Digits(userDigits)) break;
        cout << colorRed("[ERROR] Enter exactly 10 digits without spaces or symbols.") << "\n";
    }
    newComplaint.customerContact = "+880" + userDigits;

    cout << colorCyan("\nSelect Complaint Type:") << "\n";
    cout << "1. Overpricing\n2. Expired Medicine\n3. Bad Behavior\n4. Fake Medicine\n5. Other\n";
    cout << "Enter Choice (1-5): ";
    int issueChoice;
    issueChoice = getSafeInt();
    if (issueChoice < 1 || issueChoice > 5) {
        cout << colorRed("\n[ERROR] Invalid complaint type.") << "\n";
        return;
    }
    const string issueTypes[5] = {
        "Overpricing", "Expired Medicine", "Bad Behavior", "Fake Medicine", "Other"
    };
    newComplaint.issueType = issueTypes[issueChoice - 1];

    cin.ignore(numeric_limits<streamsize>::max(), '\n');
    while (true) {
        cout << "Describe the issue (maximum 100 characters): ";
        getline(cin, newComplaint.description);
        if (newComplaint.description.length() > 100) {
            cout << colorRed("[ERROR] Description is " +
                to_string(newComplaint.description.length()) +
                " characters; maximum allowed is 100.") << "\n";
            continue;
        }
        newComplaint.description = trim(newComplaint.description);
        if (newComplaint.description.empty()) {
            cout << colorRed("[ERROR] Description cannot be empty.") << "\n";
            continue;
        }
        break;
    }

    newComplaint.date = getCurrentDateTimeString();
    cout << colorCyan("Complaint Date & Time: " + newComplaint.date) << "\n";

    complaintDatabase.push_back(newComplaint);
    saveDataToFiles();
    cout << colorGreen("\n[SUCCESS] Complaint " + newComplaint.complaintId +
        " filed and saved successfully.") << "\n";
}

string getComplaintStatusColor(const string& status) {
    if (status == "Resolved") return colorGreen(status);
    if (status == "Dismissed") return colorRed(status);
    return colorYellow(status);
}

void displayComplaintDetails(const Complaint& complaint) {
    cout << "Complaint ID     : " << complaint.complaintId << "\n";
    cout << "Pharmacy ID      : " << complaint.pharmacyId << "\n";
    for (const auto& pharmacy : pharmacyInfoDatabase) {
        if (pharmacy.pharmacyId == complaint.pharmacyId) {
            cout << "Pharmacy Name    : " << pharmacy.pharmacyName << "\n";
            break;
        }
    }
    cout << "Customer Name    : " << complaint.customerName << "\n";
    cout << "Customer Contact : " << complaint.customerContact << "\n";
    cout << "Issue Type       : " << complaint.issueType << "\n";
    cout << "Description      : " << complaint.description << "\n";
    cout << "Date             : " << complaint.date << "\n";
    cout << "Status           : " << getComplaintStatusColor(complaint.status) << "\n";
    cout << "Admin Remarks    : " << complaint.adminRemarks << "\n";
}

void trackComplaintStatus() {
    clearScreen();
    cout << colorCyan("\n--- TRACK COMPLAINT STATUS ---") << "\n";
    cout << "Enter Complaint ID (0 to Cancel): ";
    string complaintId;
    cin >> complaintId;
    if (complaintId == "0") return;
    complaintId = trim(complaintId);

    for (const auto& complaint : complaintDatabase) {
        if (complaint.complaintId == complaintId) {
            cout << "\n";
            displayComplaintDetails(complaint);
            return;
        }
    }
    cout << colorRed("\n[ERROR] Complaint ID not found.") << "\n";
}

void publicCustomerVerification() {
    while (true) {
        clearScreen();
        cout << "\n>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>\n";
        cout << colorCyan("     CUSTOMER PUBLIC INFORMATION PORTAL     ") << "\n";
        cout << "---------------------------------------------\n";
        cout << "1. Search Medicine Stock by Group\n2. Verify Medicine Authenticity & Expiry (By Batch)\n3. View Pharmacy Profile & Staff Details\n4. Pharmacy Near Me (Find Nearby Pharmacies)\n5. File a Complaint Against a Pharmacy\n6. Track Complaint Status\n0. Back to Main Menu\nEnter Choice (0-6): ";

        int option;
        option = getSafeInt();
        if (option == 1) { searchMedicineByGroup(); pauseScreen(); }
        else if (option == 2) { verifyMedicineByBatch(); pauseScreen(); }
        else if (option == 3) { showPharmacyStaffInfo(); pauseScreen(); }
        else if (option == 4) { findPharmaciesNearMe(); pauseScreen(); }
        else if (option == 5) { filePharmacyComplaint(); pauseScreen(); }
        else if (option == 6) { trackComplaintStatus(); pauseScreen(); }
        else if (option == 0) break; 
    }
}

