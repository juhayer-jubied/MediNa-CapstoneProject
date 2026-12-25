#pragma once

#include "Globals.h"

// pharmacy admin dashboard and pos

void checkLowStockAlerts() {
    bool hasLowStock = false;
    for (const auto& sup : supplyDatabase) {
        if (sup.pharmacyId == currentUser.entityId) {
            int rec = getTotalSuppliedToPharmacy(sup.batchNumber, currentUser.entityId);
            int sold = getTotalSoldByPharmacy(sup.batchNumber, currentUser.entityId);
            int rem = rec - sold;

            if (rem < 10 && rem > 0) {
                if (!hasLowStock) cout << colorYellow("\n[LOW STOCK WARNINGS]:") << "\n";
                cout << colorYellow(" -> Batch [" + sup.batchNumber + "] has only " + to_string(rem) + " pcs remaining!") << "\n";
                hasLowStock = true;
            }
        }
    }
}

void pharmacySalesCounter() {
    clearScreen();
    cout << colorCyan("\n--- LIVE PHARMACY COUNTER (" + currentUser.entityName + ") ---") << "\n";
    string batch;
    cout << "Enter Medicine Batch Number (0 to Cancel): ";
    cin >> batch;
    if (batch == "0") return; 

    // expairy check for the batch
    for (const auto& prod : productionDatabase) {
        if (prod.batchNumber == batch) {
            if (isExpired(prod.expDate)) {
                cout << colorRed("\n[CRITICAL ERROR] Cannot sell medicine! This batch is EXPIRED!") << "\n";
                return;
            }
            break;
        }
    }

    double unitPrice = getUnitPriceForBatch(batch);
    int received = getTotalSuppliedToPharmacy(batch, currentUser.entityId);
    int sold = getTotalSoldByPharmacy(batch, currentUser.entityId);
    int currentStock = received - sold;

    cout << "LIVE STOCK: " << currentStock << " pcs | Price: " << unitPrice << " BDT\n";
    cout << "Enter Sell Quantity: ";
    int sellQty;
    sellQty = getSafeInt();

    if (sellQty > 0 && sellQty <= currentStock) {
        double totalBill = sellQty * unitPrice;
        string salesId = generateNextSalesId(currentUser.entityId);
        salesDatabase.push_back({salesId, batch, currentUser.entityId, sellQty, totalBill});
        saveDataToFiles();

        cout << colorGreen("\n[SUCCESS] Sale Completed!") << "\n";
        cout << "Sales ID: " << salesId << "\n";
        cout << "Total Bill: " << totalBill << " BDT\n";

        string groupName = "";
        for (const auto& prod : productionDatabase) {
            if (prod.batchNumber == batch) {
                groupName = prod.drugGroup;
                break;
            }
        }

        generatePrintedInvoice(currentUser.entityName, batch, groupName, sellQty, unitPrice, totalBill);
    } else {
        cout << colorRed("\n[ERROR] Invalid Quantity or Insufficient Stock!") << "\n";
    }
}

void showPharmacySalesHistory() {
    clearScreen();
    cout << colorCyan("\n--- DETAILED SALES HISTORY (" + currentUser.entityName + ") ---") << "\n";
    cout << left << setw(12) << "SALES ID" << setw(20) << "BATCH NO" << setw(22) << "COMPANY NAME"
         << setw(18) << "DRUG GROUP" << setw(12) << "QUANTITY"
         << setw(14) << "UNIT PRICE" << "TOTAL PRICE\n";
    cout << "------------------------------------------------------------------------------------------------------\n";

    bool hasRecords = false;
    for (const auto& sale : salesDatabase) {
        if (sale.pharmacyId != currentUser.entityId) continue;

        for (const auto& production : productionDatabase) {
            if (production.batchNumber == sale.batchNumber) {
                ostringstream unitPrice;
                unitPrice << fixed << setprecision(2) << production.unitPrice;
                ostringstream totalPrice;
                totalPrice << fixed << setprecision(2) << sale.totalPrice;

                cout << left << setw(12) << sale.salesId << setw(20) << sale.batchNumber
                     << setw(22) << production.companyName << setw(18) << production.drugGroup
                     << setw(12) << sale.soldQuantity << setw(14) << unitPrice.str()
                     << totalPrice.str() << "\n";
                hasRecords = true;
                break;
            }
        }
    }

    if (!hasRecords) cout << "No sales history found for this pharmacy.\n";
}

void pharmacyInventoryReport() {
    clearScreen();
    cout << "\n>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>\n";
    cout << colorCyan("    INVENTORY & SALES REPORT: " + currentUser.entityName) << "\n";
    cout << "---------------------------------------------\n";

    double totalRevenue = 0.0;
    for (const auto& sup : supplyDatabase) {
        if (sup.pharmacyId == currentUser.entityId) {
            string batch = sup.batchNumber;
            int rec = getTotalSuppliedToPharmacy(batch, currentUser.entityId);
            int sold = getTotalSoldByPharmacy(batch, currentUser.entityId);
            cout << "Batch: " << batch << " | Rec: " << rec << " | Sold: " << sold << " | Stock: " << (rec - sold) << "\n";
        }
    }
    for (const auto& sale : salesDatabase) {
        if (sale.pharmacyId == currentUser.entityId) totalRevenue += sale.totalPrice;
    }
    ostringstream formattedRevenue;
    formattedRevenue << fixed << setprecision(2) << totalRevenue;
    cout << "-------------------------------------------------------\n";
    cout << colorGreen(" TOTAL PHARMACY REVENUE: " + formattedRevenue.str() + " BDT") << "\n";
}

void openPharmacyDashboard() {
    while (isLoggedIn) {
        clearScreen();
        checkLowStockAlerts();
        cout << "\n>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>\n";
        cout << colorCyan("       DASHBOARD: " + currentUser.entityName) << "\n";
        cout << "---------------------------------------------\n";
        cout << "1. Live Counter POS (Sell Medicine)\n2. View Detailed Sales History\n"
             << "3. View Stock & Revenue Report\n0. Logout\nEnter Choice (0-3): ";

        int choice;
        choice = getSafeInt();
        if (choice == 1) { pharmacySalesCounter(); pauseScreen(); }
        else if (choice == 2) { showPharmacySalesHistory(); pauseScreen(); }
        else if (choice == 3) { pharmacyInventoryReport(); pauseScreen(); }
        else if (choice == 0) { isLoggedIn = false; break; }
    }
}

