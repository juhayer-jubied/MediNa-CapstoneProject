#pragma once

#include <iostream>
#include <string>
#include <vector>
#include <fstream>
#include <cstdio>
#include <sstream>
#include <iomanip>
#include <cctype>
#include <ctime>
#include <cstdlib>
#include <limits>
#include <stdexcept>
#include <future>
#include <chrono>
#include <algorithm>

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <direct.h>
#include <io.h>
#else
#include <sys/stat.h>
#include <dirent.h>
#endif

#if defined(_WIN32) && defined(__MINGW32__)
#include <process.h>
#endif

#ifndef _WIN32
#include <unistd.h>
#endif

using namespace std;

/*
//        06 October, 2026
//        sob kichur structure define kora hoiche ageee
*/



// joto user id, pass ache tar jonno ei structure 

struct User {
    string username;
    string password;    
    string role;        // amra duita role niye kaj kortechi (Company & Pharmacy)
    string entityId;    // Company ar Pharmacy er ID er jonno 
    string entityName;  // Company r Pharmacy naam show koranur jonno 
};


// Pharmacy er staff er jonno ei structure

struct Employee {
    string name;
    string gender;
    int age;
    string role;         // apatoto 3 ta role niye kaj korbo (Salesman, Pharmacist, Assistant)
};


// Pharmacy er details er jonno ei structure

struct PharmacyDetails {
    string pharmacyId;
    string pharmacyName;
    string ownerName;
    string fullAddress;      
    string areaLocation;     
    string contactNumber;    
    string googleMapsUrl;
    vector<Employee> staffList;      // vecot er kaj hoilo memory te extra jayga na neya
};


// Production er jonno ei structure

struct ProductionRecord {
    string batchNumber;
    string companyName;
    string drugGroup;
    int totalQuantity;  // Quantity bolte buzhanu hocche je ki poriman product banano hoiche
    double unitPrice;   // Per piece price
    string prodDate;    // DD-MM-YYYY -> eita amra <ctime> diye auto generate korbo, if possible
    string expDate;     // DD-MM-YYYY 
};
// Jodi somvob hoy tahole amra porer update a emon korbo jeno company admin caileo ager
// kuno date input diye na pare

// expiray date jeno production date er age dite na pare tar bebostao korbo porer update a




// Supply er jonno ei structure

struct SupplyRecord {
    string supplyId;    // S01A, S04B
    string batchNumber;
    string pharmacyId;
    int quantity;
    string supplyDate;  // supply date auto generate korbo, <ctime> use kore
};

struct SalesRecord {
    string salesId;
    string batchNumber;
    string pharmacyId;
    int soldQuantity;
    double totalPrice;  
};



// prothom dike chilo na, notun update a complaint er jonno ei structure add kora hoiche

struct Complaint {
    string complaintId;
    string pharmacyId;
    string customerName;
    string customerContact;
    string issueType;
    string description;
    string date;
    string status;
    string adminRemarks;
};

// ------------------------------------------
// Shared global database objects (defined in Globals.cpp)
// ------------------------------------------
extern vector<User> allUsers;
extern vector<PharmacyDetails> pharmacyInfoDatabase;
extern vector<ProductionRecord> productionDatabase;
extern vector<SupplyRecord> supplyDatabase;
extern vector<SalesRecord> salesDatabase;
extern vector<Complaint> complaintDatabase;

extern User currentUser;
extern bool isLoggedIn;

// Apatoto 4 ta drug group niye kaj korbo, jodi porer update a aro 
// add korte hoy tahole easily add kora jabe

const string DRUG_GROUPS[4] = {"Antibiotics", "Painkillers", "Antacids", "Paracetamol"};

// ------------------------------------------
// Function declarations (definitions are in Globals.cpp)
// ------------------------------------------
void clearScreen();
void pauseScreen();
string colorRed(const string& text);
string colorGreen(const string& text);
string colorYellow(const string& text);
string colorCyan(const string& text);
int getSafeInt();

string encryptDecrypt(const string& input);
string encodePassword(const string& password);
string decodePassword(const string& storedPassword);

string trim(const string& str);
bool isValidName(const string& name);
bool isValidBD10Digits(const string& userDigits);
bool isValidDateFormat(const string& date);

vector<string> parseCSVLine(const string& line);
string escapeCSVField(const string& field);

int getCurrentDateNumeric();
string getCurrentDateString();
string getCurrentDateTimeString();
int parseDateToNumeric(const string& dateStr);
bool isExpired(const string& expDateStr);

string generateNextSalesId(const string& pharmacyId);

void loadDataFromFiles();
void saveDataToFiles();

int getCompanyProductionCount(const string& compName);
int getCompanySupplyCount(const string& compName);
int getTotalSuppliedByBatch(string batch);
int getTotalSuppliedToPharmacy(string batch, string pharmacyId);
int getTotalSoldByPharmacy(string batch, string pharmacyId);
double getUnitPriceForBatch(string batch);
string extractMMYYFromDate(const string& dateStr);
void printPharmacyProfile(const PharmacyDetails& pharm);
void generatePrintedInvoice(string pName, string batch, string groupName, int qty, double price, double total);
