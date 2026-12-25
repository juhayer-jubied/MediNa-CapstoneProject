#pragma once

#include "Globals.h"

// secured login and register section

void registerNewUser() {
    clearScreen();
    cout << "\n>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>\n";
    cout << colorCyan("       DYNAMIC USER REGISTRATION PORTAL     ") << "\n";
    cout << "---------------------------------------------\n";
    User newUser;
    cout << "Enter Username (0 to Cancel): ";
    cin >> newUser.username;
    if (newUser.username == "0") return;
    newUser.username = trim(newUser.username);

    // username ache kina check kore

    for (const auto& u : allUsers) {
        if (u.username == newUser.username) {
            cout << colorRed("[ERROR] Username already exists!") << "\n";
            pauseScreen();
            return;
        }
    }

    cout << "Enter Password (0 to Cancel): ";
    cin >> newUser.password;
    if (newUser.password == "0") return;
    newUser.password = trim(newUser.password);

    cout << "Select Role (1. COMPANY, 2. PHARMACY) (0 to Cancel): ";
    int r;
    r = getSafeInt();
    if (r == 0) return;
    if (r != 1 && r != 2) {
        cout << colorRed("\n[ERROR] Only COMPANY or PHARMACY accounts can be registered.") << "\n";
        pauseScreen();
        return;
    }
    newUser.role = (r == 1) ? "COMPANY" : "PHARMACY";

    cout << "Enter Entity ID (e.g. 3 for Company, DSC_04 for Pharmacy) (0 to Cancel): ";
    cin >> newUser.entityId;
    if (newUser.entityId == "0") return;
    newUser.entityId = trim(newUser.entityId);

    cin.ignore();
    cout << "Enter Display Name (0 to Cancel): ";
    getline(cin, newUser.entityName);
    if (newUser.entityName == "0") return;
    newUser.entityName = trim(newUser.entityName);

    allUsers.push_back(newUser);
    saveDataToFiles();
    cout << colorGreen("\n[SUCCESS] User Registered Successfully! You can now login.") << "\n";
    pauseScreen();
}

bool handleLogin() {
    clearScreen();
    string user, pass;
    cout << "\n>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>\n";
    cout << colorCyan("             SYSTEM LOGIN PANEL             ") << "\n";
    cout << "---------------------------------------------\n";
    cout << "1. Company\n2. Pharmacy\n0. Cancel\nChoose Role: ";
    int roleChoice;
    roleChoice = getSafeInt();
    if (roleChoice == 0) return false;
    if (roleChoice != 1 && roleChoice != 2) {
        cout << colorRed("\n[ERROR] Invalid role selection.") << "\n";
        pauseScreen();
        return false;
    }
    const string selectedRole = (roleChoice == 1) ? "COMPANY" : "PHARMACY";

    cout << "Enter Username (0 to Cancel): ";
    cin >> user;
    if (user == "0") return false; 

    cout << "Enter Password : ";
    cin >> pass;

    user = trim(user);
    pass = trim(pass);

    for (size_t i = 0; i < allUsers.size(); i++) {
        if (allUsers[i].role == selectedRole &&
            allUsers[i].username == user && allUsers[i].password == pass) {
            currentUser = allUsers[i];
            isLoggedIn = true;
            cout << colorGreen("\n[SUCCESS] Login Successful! Welcome " + currentUser.entityName) << "\n";
            pauseScreen();
            return true;
        }
    }

    cout << colorRed("\n[ERROR] Invalid Username or Password!") << "\n";
    pauseScreen();
    return false;
}

