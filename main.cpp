#include "Globals.h"
#include "AIAssistant.h"
#include "CustomerPortal.h"
#include "SecurityAndAccount.h"
#include "RegulatoryAuthority.h"
#include "CompanyAdmin.h"
#include "PharmacyAdminPOS.h"

// main function

int main() {
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
#endif
    loadDataFromFiles();

    while (true) {
        clearScreen();
        cout << "\n>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>\n";
        cout << colorCyan("      PHARMA MANAGEMENT & TRACKING SYSTEM   ") << "\n";
        cout << "---------------------------------------------\n";
        cout << "1. Public Customer Portal\n"
             << "2. System Login (Company / Pharmacy)\n"
             << "3. New Registration (Company / Pharmacy)\n"
             << "4. Regulatory Authority Portal\n"
             << "5. Talk with MediNa AI Assistant\n"
             << "0. Exit System\nEnter Choice (0-5): ";

        int mainChoice;
        mainChoice = getSafeInt();

        if (mainChoice == 1) publicCustomerVerification();
        else if (mainChoice == 2) {
            if (handleLogin()) {
                if (currentUser.role == "COMPANY") openCompanyDashboard();
                else if (currentUser.role == "PHARMACY") openPharmacyDashboard();
            }
        } 
        else if (mainChoice == 3) registerNewUser();
        else if (mainChoice == 4) regulatoryAuthorityPortal();
        else if (mainChoice == 5) mediNaAiAssistantPortal();
        else if (mainChoice == 0) {
            saveDataToFiles();
            cout << colorGreen("\nAll Data Has Been Saved Successfully. Exiting System. Thank you!\n");
            break;
        } 
        else {
            cout << colorRed("\n[ERROR] Invalid Input!\n");
            pauseScreen();
        }
    }

    return 0;
}
