#include "Globals.h"

/*
//        console a jeno main point gula sundor kore colorful
//        vabe dekhay tai ei function use kora hoiche 
*/

void clearScreen() {           // terminal er **clear** likhlei sob clear hoye jabe
    cout << "\033[2J\033[3J\033[H" << flush;
}

// \033[ mane escape character 
// 2J mane sob clear 
// 3J mane scrollback clear 
// H mane cursor ke top left e niye asha

void pauseScreen() {
    cout << "\nPress Enter to continue...";
    cin.ignore(numeric_limits<streamsize>::max(), '\n');
    cin.get();
}

string colorRed(const string& text) { return "\033[1;31m" + text + "\033[0m"; }
string colorGreen(const string& text) { return "\033[1;32m" + text + "\033[0m"; }
string colorYellow(const string& text) { return "\033[1;33m" + text + "\033[0m"; }
string colorCyan(const string& text) { return "\033[1;36m" + text + "\033[0m"; }

int getSafeInt() {
    int value;
    while (!(cin >> value)) {
        cin.clear();
        cin.ignore(numeric_limits<streamsize>::max(), '\n');
        cout << colorRed("[ERROR] Invalid input! Please enter a valid number: ");
    }
    return value;
}

//    In-Memory Database er jonno vector use kora hoiche
//    we are usign .csv files to store data


vector<User> allUsers;
vector<PharmacyDetails> pharmacyInfoDatabase; 
vector<ProductionRecord> productionDatabase;   
vector<SupplyRecord> supplyDatabase;           
vector<SalesRecord> salesDatabase;             
vector<Complaint> complaintDatabase;

User currentUser;
bool isLoggedIn = false;




// New update a ei encription system ta add kora hoiche 
// Ei function gula sob password er jonno use kora hoiche
// jeno password ta encrypt hoye thake  
// Ai er help niye bananu hoiche

string encryptDecrypt(const string& input) {
    char key = 'K'; 
    string output = input;
    for (size_t i = 0; i < input.size(); i++) {
        output[i] = input[i] ^ key;
    }
    return output;
}

string encodePassword(const string& password) {
    const string hexDigits = "0123456789ABCDEF";
    string encrypted = encryptDecrypt(password);
    string encoded = "HEX:";
    for (unsigned char character : encrypted) {
        encoded += hexDigits[character >> 4];
        encoded += hexDigits[character & 0x0F];
    }
    return encoded;
}

string decodePassword(const string& storedPassword) {
    const string prefix = "HEX:";
    if (storedPassword.compare(0, prefix.size(), prefix) != 0) {
        return encryptDecrypt(storedPassword);
    }

    string encrypted;
    for (size_t i = prefix.size(); i + 1 < storedPassword.size(); i += 2) {
        int high = isdigit(storedPassword[i]) ? storedPassword[i] - '0' : toupper(storedPassword[i]) - 'A' + 10;
        int low = isdigit(storedPassword[i + 1]) ? storedPassword[i + 1] - '0' : toupper(storedPassword[i + 1]) - 'A' + 10;
        if (high < 0 || high > 15 || low < 0 || low > 15) return encryptDecrypt(storedPassword);
        encrypted += static_cast<char>((high << 4) | low);
    }
    if ((storedPassword.size() - prefix.size()) % 2 != 0) return encryptDecrypt(storedPassword);
    return encryptDecrypt(encrypted);
}


// .csv file use korar karone, first ber er moto program run korle comppany A er admin pannel a
// login korte somossa hoito, jeita kuno vabei fix kora jacchilo na,
// that's why amra Ai help niye ei problem ta fix korar jonno nicher function ta develop korechi

// ei function mainly detect kore je login er somoy kuno user id pass a kuno hidden character
// ba extra space ache kina, jodi thake tahole oigula fix kore

string trim(const string& str) {
    size_t first = str.find_first_not_of(" \t\n\r");
    if (string::npos == first) return "";
    size_t last = str.find_last_not_of(" \t\n\r");
    return str.substr(first, (last - first + 1));
}

bool isValidName(const string& name) {    // invalid entry dile login korte dibe na 
    if (name.empty()) return false;

    bool hasLetter = false;
    for (unsigned char character : name) {
        if (isalpha(character)) {
            hasLetter = true;
        } else if (character != ' ' && character != '.') {
            return false;
        }
    }
    return hasLetter;
}


// +880 age thekei deya thakbe to sei hisebe just baki 10 ta digit input dibe
// complain a customer er contact number 10 digit er kina 
// check korar jonno ei function ta use kora hoiche

bool isValidBD10Digits(const string& userDigits) {
    if (userDigits.length() != 10) return false;
    for (unsigned char character : userDigits) {
        if (!isdigit(character)) return false;
    }
    return true;
}


// digit er jaygay onno kichu input dile auto block kore dibe 
// full system a DD-MM-YYYY er bahire onno formate use korte parbe na 

bool isValidDateFormat(const string& date) {
    if (date.length() != 10 || date[2] != '-' || date[5] != '-') return false;

    for (size_t i = 0; i < date.length(); ++i) {
        if (i != 2 && i != 5 && !isdigit(static_cast<unsigned char>(date[i]))) {
            return false;
        }
    }

    int day = stoi(date.substr(0, 2));
    int month = stoi(date.substr(3, 2));
    int year = stoi(date.substr(6, 4));
    if (year < 1 || month < 1 || month > 12) return false;

    const int daysInMonth[12] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    int maxDay = daysInMonth[month - 1];
    bool isLeapYear = (year % 400 == 0) || (year % 4 == 0 && year % 100 != 0);
    if (month == 2 && isLeapYear) maxDay = 29;

    return day >= 1 && day <= maxDay;
}



// .csv file er joto kaj kam ache sob ei duita function a


// .csv file theke data read korar jonno ei function ta use kora hoiche 
// ei function er main kaj hoilo .csv file gular prottek ta line theke comma gula 
// detect kore oi line ta ke alada alada string a convert kore vector a store kora
vector<string> parseCSVLine(const string& line) {
    vector<string> result;
    string token;                               // comma gula te token generate kore
    bool inQuotes = false;        // inQuotes diye check kore comma "" er vitore na bahire
    // jodi comma "" er vitore thake tahole oigula ignore kore, then ++i diye porer ta abar check kore

    for (size_t i = 0; i < line.size(); ++i) {
        char character = line[i];
        if (character == '"') {
            if (inQuotes && i + 1 < line.size() && line[i + 1] == '"') {
                token += '"';
                ++i;
            } else {
                inQuotes = !inQuotes;
            }
        } else if (character == ',' && !inQuotes) {
            result.push_back(trim(token));
            token.clear();
        } else {
            token += character;
        }
    }
    result.push_back(trim(token));
    return result;
}


// ei function er main kaj .csv file a dara write/store korar somoy file er 
// structure a jeno kuno problem na hoy sei dike kheal rakha 

string escapeCSVField(const string& field) {
    if (field.find_first_of(",\"\r\n") == string::npos) return field;
    // ei khane check kore file kuno comma, double quote, new line ache kina
    // jodi na thake tahole tahole oi gula jemon ache temon ei direct return kore
    // jodi thake tahole oigula ke escape kore
    // escape mane hoilo double quote diye data gular formation thik rakha

    // formation thik rakhar jonno nicher moto kaj kora hoiche
    string escaped = "\"";
    for (char character : field) {
        if (character == '"') escaped += "\"\"";
        else escaped += character;
    }
    return escaped + "\"";
}



// 2nd update a ei function ta add kora hoiche
// Ai er help niye ei sob ta kora hoiche 

// ei function er kaj hoilo current date ke numeric format a convert kora
// jemon 06-10-2026 ke 20261006 a convert kora
int getCurrentDateNumeric() {
    time_t t = time(0); // pc current time seconds hisebe niye ase
    tm* now = localtime(&t);  // oi seconds ke DD MM YYYY a convert kore
    int year = now->tm_year + 1900; // 1900 theke koto boro ta bahir kore, tai 1900 jur kore correct korchi
    int month = now->tm_mon + 1; // 0 theke 11 porjonto thake, tai 1 jur kore correct korchi mane 1 theke 12
    int day = now->tm_mday; // 1 theke 31 porjonto thake, tai direct use kora jabe
    return year * 10000 + month * 100 + day; // final numeric format a convert kore return korchi
}


// ei function er kaj hoilo current date ke string format a convert kora
// jeno manuser pokkhe read kora easy hoy

string getCurrentDateString() {
    time_t currentTime = time(0);
    tm* localTime = localtime(&currentTime);
    if (localTime == nullptr) {   // jodi local device theke time nite zhamela hoy tahole error dekhabe
        throw runtime_error("Unable to determine the current local date.");
    }  // mane error throw kore

    char dateBuffer[11];   // date rakhar jonno 11 size er ekta character arry banay
    if (strftime(dateBuffer, sizeof(dateBuffer), "%d-%m-%Y", localTime) == 0) {
        throw runtime_error("Unable to format the current date.");
    } // time ke sundor kore DD-MM-YYYY format a convert kore dateBuffer a store kore

    return string(dateBuffer);
    // character array ke string a convert kore return kore
}

string getCurrentDateTimeString() {
    time_t currentTime = time(0);
    tm* localTime = localtime(&currentTime);
    if (localTime == nullptr) {
        throw runtime_error("Unable to determine the current local date and time.");
    }

    char dateTimeBuffer[20];
    if (strftime(dateTimeBuffer, sizeof(dateTimeBuffer), "%d-%m-%Y %I:%M %p", localTime) == 0) {
        throw runtime_error("Unable to format the current date and time.");
    }

    return string(dateTimeBuffer);
}


// DD-MM-YYYY tarikh ke YYYYMMDD songkhay convert kore

int parseDateToNumeric(const string& dateStr) {
    if (dateStr.length() != 10) return 0;
    try {
        int day = stoi(dateStr.substr(0, 2));
        int month = stoi(dateStr.substr(3, 2));
        int year = stoi(dateStr.substr(6, 4));
        return year * 10000 + month * 100 + day;
    } catch (...) {
        return 0;
    }
}


// expairy date shesh kina ta check kore

bool isExpired(const string& expDateStr) {
    int expNum = parseDateToNumeric(expDateStr);
    int currentNum = getCurrentDateNumeric();
    return currentNum > expNum;
}

// Forward Declaration
void saveDataToFiles();

string generateNextSalesId(const string& pharmacyId) {
    int highestSalesNumber = 0;
    for (const auto& sale : salesDatabase) {
        if (sale.pharmacyId != pharmacyId || sale.salesId.compare(0, 2, "SL") != 0) continue;

        string numberPart = sale.salesId.substr(2);
        if (numberPart.empty()) continue;

        int salesNumber = 0;
        bool validNumber = true;
        for (char character : numberPart) {
            if (!isdigit(static_cast<unsigned char>(character))) {
                validNumber = false;
                break;
            }
            int digit = character - '0';
            if (salesNumber > (numeric_limits<int>::max() - digit) / 10) {
                validNumber = false;
                break;
            }
            salesNumber = salesNumber * 10 + digit;
        }
        if (validNumber && salesNumber > highestSalesNumber) highestSalesNumber = salesNumber;
    }

    ostringstream salesId;
    salesId << "SL" << setw(2) << setfill('0') << (highestSalesNumber + 1);
    return salesId.str();
}

// file handeling er jonno ei function ta use kora hoiche
// .csv file theke sob data load kore vector a store korar jonno ei function ta use kora hoiche

void loadDataFromFiles() {
    allUsers.clear();
    bool needsUserSave = false;
    
    
    // file theke user load korar jonno ei function ta use kora hoiche
    ifstream userFile("users.csv");
    if (userFile.is_open()) {
        string line;
        while (getline(userFile, line)) {
            line = trim(line);
            if (line.empty()) continue;
            auto tokens = parseCSVLine(line);
            if (tokens.size() >= 5) {
                allUsers.push_back({tokens[0], decodePassword(tokens[1]), tokens[2], tokens[3], tokens[4]});
            }
        }
        userFile.close();
    }

    // default user khali thakle ei gula use kore
    if (allUsers.empty()) {
        allUsers.push_back({"compA_admin", "compA123", "COMPANY", "1", "Company A"});
        allUsers.push_back({"compB_admin", "compB123", "COMPANY", "2", "Company B"});
        allUsers.push_back({"dsc_01", "dsc123", "PHARMACY", "DSC_01", "Jomuna'r Begum Pharmacy"});
        allUsers.push_back({"dsc_02", "dsc123", "PHARMACY", "DSC_02", "PinkySmart Pharmacy"});
        allUsers.push_back({"dsc_03", "dsc123", "PHARMACY", "DSC_03", "Dadar Pharmacy"});
        allUsers.push_back({"mir_01", "mirpur123", "PHARMACY", "MIR_01", "Drugs Int Pharmacy"});
        allUsers.push_back({"mir_02", "mirpur123", "PHARMACY", "MIR_02", "AKS Pharmacy"});
        allUsers.push_back({"mir_03", "mirpur123", "PHARMACY", "MIR_03", "Lazz Pharma"});
        allUsers.push_back({"utt_01", "uttara123", "PHARMACY", "UTT_01", "Health Care Pharmacy"});
        allUsers.push_back({"utt_02", "uttara123", "PHARMACY", "UTT_02", "Tamanna Pharmacy"});
        allUsers.push_back({"utt_03", "uttara123", "PHARMACY", "UTT_03", "New Root Pharmacy"});
        needsUserSave = true;
    }

    bool hasCompanyAAdmin = false;
    for (const auto& user : allUsers) {
        if (user.username == "compA_admin") {
            hasCompanyAAdmin = true;
            break;
        }
    }
    if (!hasCompanyAAdmin) {
        allUsers.push_back({"compA_admin", "compA123", "COMPANY", "1", "Company A"});
        needsUserSave = true;
    }

    bool hasRegulatoryAuthorityAdmin = false;
    for (const auto& user : allUsers) {
        if (user.username == "dgda_admin" && user.password == "dgda123" &&
            user.role == "REGULATOR" && user.entityId == "REG_01" &&
            user.entityName == "DGDA Regulatory Authority") {
            hasRegulatoryAuthorityAdmin = true;
            break;
        }
    }
    if (!hasRegulatoryAuthorityAdmin) {
        allUsers.push_back({"dgda_admin", "dgda123", "REGULATOR", "REG_01", "DGDA Regulatory Authority"});
        needsUserSave = true;
    }

    
    vector<PharmacyDetails> defaultPharmacies;
    defaultPharmacies.push_back({
        "DSC_01", "Jomuna'r Begum Pharmacy", "Sadia Afrin Proma", "Dattapara Central Mosque", "Daffodil", "01911111101",
        "https://maps.google.com/?q=23.8820,90.2670",
        {{"Rahim Uddin", "Male", 26, "Chief Pharmacist"}, {"Karim Hossain", "Male", 22, "Sales Assistant"}, {"Nusrat Jahan", "Female", 24, "Accountant"}}
    });
    defaultPharmacies.push_back({
        "DSC_02", "PinkySmart Pharmacy", "Masrour Zahan", "Dattapara Polli Biddut", "Daffodil", "01911111102",
        "https://maps.google.com/?q=23.8830,90.2680",
        {{"Tanvir Ahmed", "Male", 28, "Senior Pharmacist"}, {"Sabrina Yeasmin", "Female", 23, "Sales Executive"}}
    });
    defaultPharmacies.push_back({
        "DSC_03", "Dadar Pharmacy", "Mahir Ajmol", "YKSG-1 Boys Hall", "Daffodil", "01911111103",
        "https://maps.google.com/?q=23.8850,90.2700",
        {{"Mehedi Hasan", "Male", 25, "Store Manager"}}
    });
    defaultPharmacies.push_back({
        "MIR_01", "Drugs Int. Pharmacy", "Md. Abdur Rasid", "60 Feet Road", "Mirpur", "01722222201",
        "https://maps.google.com/?q=23.8069,90.3687",
        {{"Rafiqul Islam", "Male", 30, "Head Pharmacist"}, {"Sumaiya Akter", "Female", 22, "Counter Assistant"}}
    });
    defaultPharmacies.push_back({
        "MIR_02", "AKS Pharmacy", "Ahmed Khan", "Kaca Bazar Masjid Road", "Mirpur", "01722222202",
        "https://maps.google.com/?q=23.7950,90.3530",
        {{"Hasan Mahmud", "Male", 27, "Pharmacist"}}
    });
    defaultPharmacies.push_back({
        "MIR_03", "Lazz Pharma", "Shanta Mariam", "6/3A Kallayanpur", "Mirpur", "01722222203",
        "https://maps.google.com/?q=23.7800,90.3600",
        {{"Sabbir Rahman", "Male", 29, "Branch Manager"}}
    });
    defaultPharmacies.push_back({
        "UTT_01", "Health Care Pharmacy", "Rahman Mia", "Rajlokkhi Complex", "Uttara", "01833333301",
        "https://maps.google.com/?q=23.8759,90.3795",
        {{"Ayesha Siddiqua", "Female", 28, "Senior Pharmacist"}}
    });
    defaultPharmacies.push_back({
        "UTT_02", "Tamanna Pharmacy", "Radit Hossain", "Poncoboti Mur", "Uttara", "01833333302",
        "https://maps.google.com/?q=23.8720,90.3850",
        {{"Sohel Rana", "Male", 26, "Counter Salesman"}}
    });
    defaultPharmacies.push_back({
        "UTT_03", "New Root Pharmacy", "Ahmed Safi", "9B/6 Airport Railway Road", "Uttara", "01833333303",
        "https://maps.google.com/?q=23.8680,90.3900",
        {{"Shahidul Alam", "Male", 32, "Pharmacist Manager"}}
    });

    pharmacyInfoDatabase.clear();
    bool needsPharmacyEmployeeSave = false;
    ifstream pharmacyFile("pharmacies.csv");
    if (pharmacyFile.is_open()) {
        string line;
        while (getline(pharmacyFile, line)) {
            line = trim(line);
            if (line.empty()) continue;
            auto tokens = parseCSVLine(line);
            if (tokens.size() >= 7 && tokens[0] != "pharmacyId") {
                pharmacyInfoDatabase.push_back({
                    tokens[0], tokens[1], tokens[2], tokens[3], tokens[4], tokens[5], tokens[6], {}
                });
            }
        }
        pharmacyFile.close();
    }
    if (pharmacyInfoDatabase.empty()) {
        pharmacyInfoDatabase = defaultPharmacies;
        needsPharmacyEmployeeSave = true;
    }
    for (auto& pharmacy : pharmacyInfoDatabase) {
        pharmacy.staffList.clear();
    }

    ifstream employeeFile("employees.csv");
    size_t loadedEmployeeCount = 0;
    if (employeeFile.is_open()) {
        string line;
        while (getline(employeeFile, line)) {
            line = trim(line);
            if (line.empty()) continue;
            auto tokens = parseCSVLine(line);
            if (tokens.size() >= 5 && tokens[0] != "pharmacyId") {
                try {
                    int age = stoi(tokens[3]);
                    for (auto& pharmacy : pharmacyInfoDatabase) {
                        if (pharmacy.pharmacyId == tokens[0]) {
                            pharmacy.staffList.push_back({tokens[1], tokens[2], age, tokens[4]});
                            ++loadedEmployeeCount;
                            break;
                        }
                    }
                } catch (const exception&) {
                    continue;
                }
            }
        }
        employeeFile.close();
    }
    if (loadedEmployeeCount == 0) {
        for (auto& pharmacy : pharmacyInfoDatabase) {
            pharmacy.staffList.clear();
            for (const auto& defaultPharmacy : defaultPharmacies) {
                if (pharmacy.pharmacyId == defaultPharmacy.pharmacyId) {
                    pharmacy.staffList = defaultPharmacy.staffList;
                    break;
                }
            }
        }
        needsPharmacyEmployeeSave = true;
    }

    // production data load korar jonno 

    productionDatabase.clear();
    ifstream prodFile("production.csv");
    if (prodFile.is_open()) {
        string line;
        while (getline(prodFile, line)) {
            line = trim(line);
            if (line.empty()) continue;
            auto tokens = parseCSVLine(line);
            if (tokens.size() >= 7) {
                productionDatabase.push_back({tokens[0], tokens[1], tokens[2], stoi(tokens[3]), stod(tokens[4]), tokens[5], tokens[6]});
            }
        }
        prodFile.close();
    }

    // supply data load korar jonno 

    supplyDatabase.clear();
    ifstream supFile("supply.csv");
    if (supFile.is_open()) {
        string line;
        while (getline(supFile, line)) {
            line = trim(line);
            if (line.empty()) continue;
            auto tokens = parseCSVLine(line);
            if (tokens.size() >= 5) {
                supplyDatabase.push_back({tokens[0], tokens[1], tokens[2], stoi(tokens[3]), tokens[4]});
            }
        }
        supFile.close();
    }

    // sales data load korar jonno 

    salesDatabase.clear();
    bool needsSalesSave = false;
    ifstream saleFile("sales.csv");
    if (saleFile.is_open()) {
        string line;
        while (getline(saleFile, line)) {
            line = trim(line);
            if (line.empty()) continue;
            auto tokens = parseCSVLine(line);
            if (tokens.size() >= 5 && tokens[0] != "salesId") {
                salesDatabase.push_back({tokens[0], tokens[1], tokens[2], stoi(tokens[3]), stod(tokens[4])});
            } else if (tokens.size() >= 4 && tokens[0] != "batchNumber") {
                salesDatabase.push_back({
                    generateNextSalesId(tokens[1]), tokens[0], tokens[1], stoi(tokens[2]), stod(tokens[3])
                });
                needsSalesSave = true;
            }
        }
        saleFile.close();
    }

    complaintDatabase.clear();
    ifstream complaintFile("complaints.csv");
    if (complaintFile.is_open()) {
        string line;
        while (getline(complaintFile, line)) {
            line = trim(line);
            if (line.empty()) continue;
            auto tokens = parseCSVLine(line);
            if (tokens.size() >= 7 && tokens[0] != "complaintId") {
                complaintDatabase.push_back({
                    tokens[0], tokens[1], tokens[2], tokens[3], tokens[4], tokens[5], tokens[6],
                    tokens.size() >= 8 ? tokens[7] : "Pending",
                    tokens.size() >= 9 ? tokens[8] : "Under Review"
                });
            }
        }
        complaintFile.close();
    }

    if (needsUserSave || needsPharmacyEmployeeSave || needsSalesSave) saveDataToFiles();
}

void saveDataToFiles() {
    // user encrepted kore save kore rakhe 
    ofstream userFile("users.csv", ios::trunc);
    if (userFile.is_open()) {
        for (const auto& u : allUsers) {
            userFile << escapeCSVField(u.username) << "," << escapeCSVField(encodePassword(u.password)) << "," << escapeCSVField(u.role) << "," << escapeCSVField(u.entityId) << "," << escapeCSVField(u.entityName) << "\n";
        }
        userFile.close();
    }

    ofstream pharmacyFile("pharmacies.csv", ios::trunc);
    if (pharmacyFile.is_open()) {
        pharmacyFile << "pharmacyId,pharmacyName,ownerName,fullAddress,areaLocation,contactNumber,googleMapsUrl\n";
        for (const auto& pharmacy : pharmacyInfoDatabase) {
            pharmacyFile << escapeCSVField(pharmacy.pharmacyId) << ","
                         << escapeCSVField(pharmacy.pharmacyName) << ","
                         << escapeCSVField(pharmacy.ownerName) << ","
                         << escapeCSVField(pharmacy.fullAddress) << ","
                         << escapeCSVField(pharmacy.areaLocation) << ","
                         << escapeCSVField(pharmacy.contactNumber) << ","
                         << escapeCSVField(pharmacy.googleMapsUrl) << "\n";
        }
        pharmacyFile.close();
    }

    ofstream employeeFile("employees.csv", ios::trunc);
    if (employeeFile.is_open()) {
        employeeFile << "pharmacyId,name,gender,age,role\n";
        for (const auto& pharmacy : pharmacyInfoDatabase) {
            for (const auto& employee : pharmacy.staffList) {
                employeeFile << escapeCSVField(pharmacy.pharmacyId) << ","
                             << escapeCSVField(employee.name) << ","
                             << escapeCSVField(employee.gender) << ","
                             << employee.age << ","
                             << escapeCSVField(employee.role) << "\n";
            }
        }
        employeeFile.close();
    }

    ofstream prodFile("production.csv", ios::trunc);
    if (prodFile.is_open()) {
        for (const auto& p : productionDatabase) {
            prodFile << p.batchNumber << "," << p.companyName << "," << p.drugGroup << "," << p.totalQuantity << "," << p.unitPrice << "," << p.prodDate << "," << p.expDate << "\n";
        }
        prodFile.close();
    }

    ofstream supFile("supply.csv", ios::trunc);
    if (supFile.is_open()) {
        for (const auto& s : supplyDatabase) {
            supFile << s.supplyId << "," << s.batchNumber << "," << s.pharmacyId << "," << s.quantity << "," << s.supplyDate << "\n";
        }
        supFile.close();
    }

    ofstream saleFile("sales.csv", ios::trunc);
    if (saleFile.is_open()) {
        for (const auto& s : salesDatabase) {
            saleFile << s.salesId << "," << s.batchNumber << "," << s.pharmacyId << ","
                     << s.soldQuantity << "," << s.totalPrice << "\n";
        }
        saleFile.close();
    }

    ofstream complaintFile("complaints.csv", ios::trunc);
    if (complaintFile.is_open()) {
        complaintFile << "complaintId,pharmacyId,customerName,customerContact,issueType,description,date,status,adminRemarks\n";
        for (const auto& complaint : complaintDatabase) {
            complaintFile << escapeCSVField(complaint.complaintId) << ","
                          << escapeCSVField(complaint.pharmacyId) << ","
                          << escapeCSVField(complaint.customerName) << ","
                          << escapeCSVField(complaint.customerContact) << ","
                          << escapeCSVField(complaint.issueType) << ","
                          << escapeCSVField(complaint.description) << ","
                          << escapeCSVField(complaint.date) << ","
                          << escapeCSVField(complaint.status) << ","
                          << escapeCSVField(complaint.adminRemarks) << "\n";
        }
        complaintFile.close();
    }
}

// ei sob helper function

int getCompanyProductionCount(const string& compName) {
    int count = 0;
    for (const auto& p : productionDatabase) {
        if (p.companyName == compName) count++;
    }
    return count;
}

int getCompanySupplyCount(const string& compName) {
    int count = 0;
    for (const auto& s : supplyDatabase) {
        for (const auto& p : productionDatabase) {
            if (p.batchNumber == s.batchNumber && p.companyName == compName) {
                count++;
                break;
            }
        }
    }
    return count;
}

int getTotalSuppliedByBatch(string batch) {
    int total = 0;
    for (size_t i = 0; i < supplyDatabase.size(); i++) {
        if (supplyDatabase[i].batchNumber == batch) total += supplyDatabase[i].quantity;
    }
    return total;
}

int getTotalSuppliedToPharmacy(string batch, string pharmacyId) {
    int total = 0;
    for (size_t i = 0; i < supplyDatabase.size(); i++) {
        if (supplyDatabase[i].batchNumber == batch && supplyDatabase[i].pharmacyId == pharmacyId) {
            total += supplyDatabase[i].quantity;
        }
    }
    return total;
}

int getTotalSoldByPharmacy(string batch, string pharmacyId) {
    int total = 0;
    for (size_t i = 0; i < salesDatabase.size(); i++) {
        if (salesDatabase[i].batchNumber == batch && salesDatabase[i].pharmacyId == pharmacyId) {
            total += salesDatabase[i].soldQuantity;
        }
    }
    return total;
}

double getUnitPriceForBatch(string batch) {
    for (size_t i = 0; i < productionDatabase.size(); i++) {
        if (productionDatabase[i].batchNumber == batch) return productionDatabase[i].unitPrice;
    }
    return 0.0;
}

string extractMMYYFromDate(const string& dateStr) {
    if (dateStr.length() == 10 && dateStr[2] == '-' && dateStr[5] == '-') {
        string month = dateStr.substr(3, 2);
        string yearLastTwo = dateStr.substr(8, 2);
        return month + yearLastTwo;
    }
    return "0000"; 
}

void printPharmacyProfile(const PharmacyDetails& pharm) {
    cout << ">>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>\n";
    cout << " Pharmacy ID      : " << pharm.pharmacyId << "\n";
    cout << " Pharmacy Name    : " << pharm.pharmacyName << "\n";
    cout << " Owner Name       : " << pharm.ownerName << "\n";
    cout << " Address          : " << pharm.fullAddress << "\n";
    cout << " Area / Location  : " << pharm.areaLocation << "\n";
    cout << " Contact Number   : " << pharm.contactNumber << "\n";
    cout << " Google Maps Link : " << pharm.googleMapsUrl << "\n";
    cout << " Total Employees  : " << pharm.staffList.size() << " Person(s)\n";
    cout << "-----------------------------------------------------------------------\n";
    cout << colorCyan("                     EMPLOYEE / STAFF DETAILS                          ") << "\n";
    cout << "-----------------------------------------------------------------------\n";
    cout << left << setw(5) << "SL" << setw(20) << "NAME" << setw(10) << "GENDER" << setw(8) << "AGE" << "ROLE/DESIGNATION\n";
    cout << "-----------------------------------------------------------------------\n";
    
    int sl = 1;
    for (const auto& emp : pharm.staffList) {
        cout << left << setw(5) << sl++ << setw(20) << emp.name << setw(10) << emp.gender << setw(8) << emp.age << emp.role << "\n";
    }
    cout << "-----------------------------------------------------------------------\n";
}

// invoice receipt generate korar jonno ei function ta use kora hoiche
void generatePrintedInvoice(string pName, string batch, string groupName, int qty, double price, double total) {
    static int invoiceNo = 1001;
    string fileName = "Invoice_" + to_string(invoiceNo++) + ".txt";
    ofstream inv(fileName);
    if (inv.is_open()) {
        inv << ">>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>\n";
        inv << "           MediNa-Pharmatrack               \n";
        inv << "---------------------------------------------\n";
        inv << " Pharmacy Name : " << pName << "\n";
        inv << " Batch Number  : " << batch << "\n";
        inv << " Group Name    : " << groupName << "\n";
        inv << " Quantity Sold : " << qty << " pcs\n";
        inv << " Unit Price    : " << fixed << setprecision(2) << price << " BDT\n";
        inv << " Total Bill    : " << total << " BDT\n";
        inv << "---------------------------------------------\n";
        inv << "     Thank you for your business!            \n";
        inv.close();
        cout << colorGreen(" [PRINT] Invoice receipt generated: " + fileName) << "\n";
    }
}
