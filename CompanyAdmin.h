#pragma once

#include "Globals.h"

// company admin dashboard

void companyProductionEntry() {
    clearScreen();
    cout << colorCyan("\n--- NEW PRODUCTION ENTRY (" + currentUser.entityName + ") ---") << "\n";
    ProductionRecord newProd;
    newProd.companyName = currentUser.entityName;

    cout << "\nSelect Drug Group:\n";
    for (int i = 0; i < 4; i++) cout << "  " << i + 1 << ". " << DRUG_GROUPS[i] << "\n";
    cout << "  0. Cancel\nEnter Choice: ";
    int groupChoice;
    groupChoice = getSafeInt();
    if (groupChoice < 1 || groupChoice > 4) return;
    newProd.drugGroup = DRUG_GROUPS[groupChoice - 1];

    cout << "Enter Production Quantity: ";
    newProd.totalQuantity = getSafeInt();
    cout << "Enter Unit Price per piece (in BDT): ";
    cin >> newProd.unitPrice;
    cout << "Enter Production Date (DD-MM-YYYY): ";
    while (cin >> newProd.prodDate) {
        if (!isValidDateFormat(newProd.prodDate)) {
            cout << colorRed("[ERROR] Invalid date. Enter a valid calendar date in DD-MM-YYYY format.") << "\n";
            cout << "Enter Production Date (DD-MM-YYYY): ";
            continue;
        }

        if (parseDateToNumeric(newProd.prodDate) > getCurrentDateNumeric()) {
            cout << colorRed("[ERROR] Production date cannot be in the future.") << "\n";
            cout << "Enter Production Date (DD-MM-YYYY): ";
            continue;
        }

        break;
    }
    if (!cin) return;

    cout << "Enter Expiry Date (DD-MM-YYYY): ";
    while (cin >> newProd.expDate) {
        if (!isValidDateFormat(newProd.expDate)) {
            cout << colorRed("[ERROR] Invalid date. Enter a valid calendar date in DD-MM-YYYY format.") << "\n";
            cout << "Enter Expiry Date (DD-MM-YYYY): ";
            continue;
        }

        if (parseDateToNumeric(newProd.expDate) <= parseDateToNumeric(newProd.prodDate)) {
            cout << colorRed("[ERROR] Expiry date must be later than the production date ("
                             + newProd.prodDate + ").") << "\n";
            cout << "Enter Expiry Date (DD-MM-YYYY): ";
            continue;
        }

        break;
    }
    if (!cin) return;

    string expCode = extractMMYYFromDate(newProd.expDate);
    string compPrefix = (currentUser.entityId == "1") ? "CPA" : "CPB";
    string companySuffix = (currentUser.entityId == "1") ? "A" : "B";

    int companyProdCount = getCompanyProductionCount(currentUser.entityName) + 1;
    string prodIdCode = "P" + (companyProdCount < 10 ? "0" + to_string(companyProdCount) : to_string(companyProdCount)) + companySuffix;
    newProd.batchNumber = compPrefix + "-G" + to_string(groupChoice) + "-" + prodIdCode + "-" + expCode;

    productionDatabase.push_back(newProd);
    saveDataToFiles();

    cout << colorGreen("\n[SUCCESS] Production Added Successfully!") << "\n";
    cout << "Batch Number: " << newProd.batchNumber << "\n";
}

void companyDispatchSupply() {
    clearScreen();
    cout << colorCyan("\n--- DISPATCH / SUPPLY MEDICINE ---") << "\n";
    string batch;
    cout << "Enter Batch Number (0 to Cancel): ";
    cin >> batch;
    if (batch == "0") return; 

    bool isMyBatch = false;
    int totalProduced = 0;
    string selectedDrugGroup;
    ProductionRecord matchedRecord;

    for (const auto& prod : productionDatabase) {
        if (prod.batchNumber == batch) {
            if (prod.companyName == currentUser.entityName) {
                isMyBatch = true;
                totalProduced = prod.totalQuantity;
                selectedDrugGroup = prod.drugGroup;
                matchedRecord = prod;
            } else {
                cout << colorRed("\n[SECURITY VIOLATION] This batch belongs to another company!") << "\n";
                return;
            }
            break;
        }
    }

    if (!isMyBatch) {
        cout << colorRed("\n[ERROR] Invalid Batch Number!") << "\n";
        return;
    }

    if (isExpired(matchedRecord.expDate)) {
        cout << colorRed("\n[CRITICAL ERROR] Cannot supply! This medicine batch is already EXPIRED.") << "\n";
        return;
    }

    int supplied = getTotalSuppliedByBatch(batch);
    int avail = totalProduced - supplied;

    if (avail <= 0) {
        cout << colorRed("\n[ERROR] Stock exhausted for this batch!") << "\n";
        return;
    }

    SupplyRecord newSupply;
    newSupply.batchNumber = batch;

    string companySuffix = (currentUser.entityId == "1") ? "A" : "B";
    int companySupCount = getCompanySupplyCount(currentUser.entityName) + 1;
    newSupply.supplyId = "S" + (companySupCount < 10 ? "0" + to_string(companySupCount) : to_string(companySupCount)) + companySuffix;

    cout << "\nAVAILABLE PHARMACIES FOR " << selectedDrugGroup << ":\n";
    cout << left << setw(14) << "PHARMACY ID" << setw(25) << "PHARMACY NAME"
         << setw(24) << "OWNER NAME" << setw(14) << "AREA" << "AVAILABLE QTY\n";
    cout << "-----------------------------------------------------------------------------------------\n";
    for (const auto& pharmacy : pharmacyInfoDatabase) {
        int groupStock = 0;
        for (const auto& production : productionDatabase) {
            if (production.drugGroup == selectedDrugGroup && !isExpired(production.expDate)) {
                int received = getTotalSuppliedToPharmacy(production.batchNumber, pharmacy.pharmacyId);
                int sold = getTotalSoldByPharmacy(production.batchNumber, pharmacy.pharmacyId);
                if (received > sold) groupStock += received - sold;
            }
        }
        cout << left << setw(14) << pharmacy.pharmacyId << setw(25) << pharmacy.pharmacyName
             << setw(24) << pharmacy.ownerName << setw(14) << pharmacy.areaLocation
             << groupStock << " pcs\n";
    }

    cout << "Select Target Pharmacy ID (0 to Cancel): ";
    cin >> newSupply.pharmacyId;
    if (newSupply.pharmacyId == "0") return;

    bool validPharmacy = false;
    for (const auto& pharmacy : pharmacyInfoDatabase) {
        if (pharmacy.pharmacyId == newSupply.pharmacyId) {
            validPharmacy = true;
            break;
        }
    }
    if (!validPharmacy) {
        cout << colorRed("[ERROR] Invalid Pharmacy ID!") << "\n";
        return;
    }

    cout << "Enter Supply Quantity (Max " << avail << "): ";
    newSupply.quantity = getSafeInt();
    if (newSupply.quantity > avail) {
        cout << colorRed("[ERROR] Exceeds available stock!") << "\n";
        return;
    }

    cout << "Enter Supply Date (DD-MM-YYYY): ";
    while (cin >> newSupply.supplyDate) {
        if (!isValidDateFormat(newSupply.supplyDate)) {
            cout << colorRed("[ERROR] Invalid date. Enter a valid calendar date in DD-MM-YYYY format.") << "\n";
            cout << "Enter Supply Date (DD-MM-YYYY): ";
            continue;
        }

        int supplyDateNumeric = parseDateToNumeric(newSupply.supplyDate);
        int prodDateNumeric = parseDateToNumeric(matchedRecord.prodDate);
        if (supplyDateNumeric < prodDateNumeric) {
            cout << colorRed("[ERROR] Supply date cannot be earlier than the production date ("
                             + matchedRecord.prodDate + ").") << "\n";
            cout << "Enter Supply Date (DD-MM-YYYY): ";
            continue;
        }

        int expiryDateNumeric = parseDateToNumeric(matchedRecord.expDate);
        if (supplyDateNumeric > expiryDateNumeric) {
            cout << colorRed("[ERROR] Supply date cannot be after the expiry date ("
                             + matchedRecord.expDate + ").") << "\n";
            cout << "Enter Supply Date (DD-MM-YYYY): ";
            continue;
        }

        break;
    }
    if (!cin) return;

    supplyDatabase.push_back(newSupply);
    saveDataToFiles();

    cout << colorGreen("\n[SUCCESS] Supply Dispatched & Saved!") << "\n";
}

void showCompanyProductionHistory() {
    clearScreen();
    cout << "\n===============================================================================================================\n";
    cout << left << setw(24) << "BATCH NO" << setw(15) << "GROUP" << setw(12) << "PRODUCED"
         << setw(12) << "SUPPLIED" << setw(18) << "REMAINING STOCK" << setw(12) << "PROD DATE"
         << setw(12) << "EXPIRY" << "\n";
    cout << "---------------------------------------------------------------------------------------------------------------\n";

    for (const auto& prod : productionDatabase) {
        if (prod.companyName == currentUser.entityName) {
            int supplied = getTotalSuppliedByBatch(prod.batchNumber);
            int remaining = prod.totalQuantity - supplied;
            string expStatus = isExpired(prod.expDate) ? colorRed(" EXPIRED") : "";

            cout << left << setw(24) << prod.batchNumber << setw(15) << prod.drugGroup << setw(12) << prod.totalQuantity
                 << setw(12) << supplied << setw(18) << (to_string(remaining) + " pcs")
                 << setw(12) << prod.prodDate << setw(12) << prod.expDate << expStatus << "\n";
        }
    }
}

void showCompanySupplyHistory() {
    clearScreen();
    cout << colorCyan("\n--- DISPATCH / SUPPLY HISTORY (" + currentUser.entityName + ") ---") << "\n";
    cout << left << setw(12) << "SUPPLY ID" << setw(24) << "BATCH NO" << setw(18) << "DRUG GROUP"
         << setw(16) << "PHARMACY ID" << setw(14) << "SUPPLIED QTY"
         << setw(16) << "AVAILABLE QTY" << "SUPPLY DATE\n";
    cout << "-------------------------------------------------------------------------------------------------------------\n";

    bool hasRecords = false;
    for (const auto& supply : supplyDatabase) {
        for (const auto& production : productionDatabase) {
            if (production.batchNumber == supply.batchNumber && production.companyName == currentUser.entityName) {
                int received = getTotalSuppliedToPharmacy(supply.batchNumber, supply.pharmacyId);
                int sold = getTotalSoldByPharmacy(supply.batchNumber, supply.pharmacyId);
                int avail = received - sold;

                cout << left << setw(12) << supply.supplyId << setw(24) << supply.batchNumber
                     << setw(18) << production.drugGroup << setw(16) << supply.pharmacyId
                     << setw(14) << supply.quantity << setw(16) << (to_string(avail) + " pcs")
                     << supply.supplyDate << "\n";
                hasRecords = true;
                break;
            }
        }
    }

    if (!hasRecords) cout << "No dispatch history found for this company.\n";
}

void openCompanyDashboard() {
    while (isLoggedIn) {
        clearScreen();
        cout << "\n>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>\n";
        cout << colorCyan("       DASHBOARD: " + currentUser.entityName + " ADMIN") << "\n";
        cout << "---------------------------------------------\n";
        cout << "1. Add New Production Entry\n2. Dispatch / Supply Medicine to Pharmacy\n3. View Production History & Remaining Stock\n4. Dispatch / Supply History\n0. Logout\nEnter Choice (0-4): ";

        int choice;
        choice = getSafeInt();
        if (choice == 1) { companyProductionEntry(); pauseScreen(); }
        else if (choice == 2) { companyDispatchSupply(); pauseScreen(); }
        else if (choice == 3) { showCompanyProductionHistory(); pauseScreen(); }
        else if (choice == 4) { showCompanySupplyHistory(); pauseScreen(); }
        else if (choice == 0) { isLoggedIn = false; break; }
    }
}

