#include <sstream>
#include <limits>
#include <iomanip>
#include <iostream>
#include <fstream>
#include <string>
#include <vector>
#include <ctime>
#include <cstdlib>
using namespace std;

// ===== 1. Console display =====
// The master switch for colours.
//   true  = coloured screen
//   false = plain screen (use this if you see strange characters like [31m)
const bool USE_COLORS = true;

// Each colour is just a short piece of text. When we print it, the
// terminal changes the colour of everything printed after it.
// (USE_COLORS ? A : B means: if USE_COLORS is true use A, otherwise use B.
//  When colours are off, every colour is an empty text "" and prints nothing.)
const string RESET   = USE_COLORS ? "\033[0m"  : "";   // back to normal colour
const string BOLD    = USE_COLORS ? "\033[1m"  : "";   // thick letters
const string RED     = USE_COLORS ? "\033[31m" : "";
const string GREEN   = USE_COLORS ? "\033[32m" : "";
const string YELLOW  = USE_COLORS ? "\033[33m" : "";
const string MAGENTA = USE_COLORS ? "\033[35m" : "";
const string CYAN    = USE_COLORS ? "\033[36m" : "";

void line() {
    cout << CYAN << string(60, '-') << RESET << "\n";
}

void title(string text) {
    cout << "\n";
    line();
    cout << "  " << BOLD << CYAN << text << RESET << "\n";
    line();
}

void menuItem(int number, string text) {
    string colour = number == 0 ? CYAN : YELLOW;
    cout << colour << right << setw(3) << number << ".  " << RESET << text << "\n";
}

// Print an error message in red (something went wrong).
void showError(string message) {
    cout << RED << message << RESET << "\n";
}

// Print a success message in green (something worked).
void showSuccess(string message) {
    cout << GREEN << message << RESET << "\n";
}

// Return a battery percent as coloured text:
//   more than 50  -> green (good)
//   21 to 50      -> yellow (careful)
//   20 or less    -> red (low)
string colorBattery(int percent) {
    string color = RED;                       // start by assuming it is low
    if (percent > 50) color = GREEN;          // plenty of battery
    else if (percent > 20) color = YELLOW;    // so-so battery
    return color + to_string(percent) + "%" + RESET;   // e.g. green "90%"
}

// Return a vehicle status as coloured text.
string colorStatus(string status) {
    if (status == "AVAILABLE") return GREEN + status + RESET;   // can be rented
    if (status == "CHARGING") return CYAN + status + RESET;
    if (status == "IN-USE") return YELLOW + status + RESET;     // someone is riding it
    return RED + status + RESET;                                // MAINTENANCE or MISSING: a problem
}

// Return "Yes" or "No" as plain text.
string yesNo(bool value) {
    if (value) return "Yes";
    return "No";
}

// Return "Yes" or "No" with a colour.
// yesIsGood = true  -> "Yes" is green and "No" is red   (example: can be rented)
// yesIsGood = false -> "Yes" is red and "No" is green   (example: wallet frozen)
string colorYesNo(bool value, bool yesIsGood) {
    bool good = (value == yesIsGood);         // is this answer a good thing?
    if (good) return GREEN + yesNo(value) + RESET;
    return RED + yesNo(value) + RESET;
}

// ===== 2. Wallet and vehicle classes =====
// ---------- Wallet: holds a rider's money ----------
class Wallet {
private:                 // private = only the Wallet's own functions can touch these
    int balance;         // how many rupees are in the wallet
    bool frozen;         // true = the wallet is blocked (nobody can use it)
public:
    // Constructor: runs when a Wallet is created. A new wallet is empty and not frozen.
    Wallet() {
        balance = 0;
        frozen = false;
    }
    // "Getters": the outside world can LOOK at the private values with these.
    int getBalance() { return balance; }      // gives back the money inside
    bool isFrozen() { return frozen; }        // gives back true or false
    // Block the wallet (used when a vehicle is stolen).
    void freeze() { frozen = true; }
    // Used when loading from a file: sets both values at once.
    void setAll(int newBalance, bool newFrozen) {
        balance = newBalance;
        frozen = newFrozen;
    }
    // Put money in. Only works if the wallet is not frozen and the amount is above 0.
    void Deposit(int amount) {
        if (frozen == false && amount > 0) balance += amount;
    }
    // Take money out. Gives back true if it worked, false if it was not possible.
    bool Withdraw(int amount) {
        if (frozen) return false;             // frozen wallet: refuse
        if (amount <= 0) return false;        // nonsense amount: refuse
        if (amount > balance) return false;   // not enough money: refuse
        balance -= amount;           // everything is fine: take the money
        return true;                          // tell the caller "it worked"
    }
    // Take the fare of a finished ride. A finished ride must be paid,
    // even if the wallet goes below zero, so there are no checks here.
    void chargeFare(int amount) {
        balance -= amount;
    }
};

// ---------- Vehicle: the PARENT class (abstract) ----------
// Every vehicle (scooter, car ...) has these members and functions.
class Vehicle {
public:
    int id;              // the vehicle number: 1, 2, 3 ...
    string model;        // name of the model, for example "Nissan-Leaf"
    int battery;         // percent, 0 to 100
    string status;       // AVAILABLE, CHARGING, IN-USE, MAINTENANCE or MISSING
    long long chargeTick = 0;
    int hubId;           // positive = dock, negative = street near that hub, 0 = no hub

    // Constructor: sets up a new vehicle with the three values we are given.
    Vehicle(int newId, string newModel, int newBattery) {
        id = newId;                  // remember the id
        model = newModel;            // remember the model
        battery = newBattery;        // remember the battery
        updateParkedStatus();
        hubId = 0;                   // and starts on the street
    }
    bool canRent() {
        if (status == "CHARGING") return battery > 50;
        return status == "AVAILABLE" && battery >= 15;
    }

    void updateParkedStatus() {
        if (battery < 15) status = "MAINTENANCE";
        else status = "AVAILABLE";
    }

    // Destructor: runs when the object is destroyed. "virtual" makes sure the
    // right cleanup runs when we delete a child through a parent pointer.
    virtual ~Vehicle() { }

    // Every child MUST write these four (= 0 means "no body here").
    // Each child answers in its own way: this is POLYMORPHISM.
    virtual string typeName() = 0;        // the name: "Scooter", "Car" ...
    virtual int ratePerMinute() = 0;      // rupees per minute
    virtual int fullRangeKm() = 0;        // km you can drive on a full battery
    virtual int ecoPercent() = 0;         // discount for parking at a hub

    // Range left right now = full range x battery / 100.
    // Example: full range 30 km, battery 90  ->  30 * 90 / 100 = 27 km.
    int rangeKm() { return fullRangeKm() * battery / 100; }
};

// ---------- The CHILDREN of Vehicle ----------
// A Scooter IS a Vehicle (": public Vehicle"), so it has id, model, battery ...
class Scooter : public Vehicle {
public:
    // The constructor passes its values up to the parent's constructor.
    Scooter(int newId, string newModel, int newBattery) : Vehicle(newId, newModel, newBattery) { }
    // Our own answers to the four questions the parent asked:
    string typeName() override { return "Scooter"; }
    int ratePerMinute() override { return 6; }     // a scooter costs Rs.6 per minute
    int fullRangeKm() override { return 50; }      // 50 km on a full battery
    int ecoPercent() override { return 15; }       // 15% discount for parking at a hub
};

class Car : public Vehicle {
public:
    Car(int newId, string newModel, int newBattery) : Vehicle(newId, newModel, newBattery) { }
    string typeName() override { return "Car"; }
    int ratePerMinute() override { return 15; }    // a car costs Rs.15 per minute
    int fullRangeKm() override { return 250; }
    int ecoPercent() override { return 10; }       // 10% discount at a hub
};

class LuxuryCar : public Car {          // a LuxuryCar is a Car (child of a child)
public:
    LuxuryCar(int newId, string newModel, int newBattery) : Car(newId, newModel, newBattery) { }
    // The luxury car replaces the Car answers with its own:
    string typeName() override { return "LuxuryCar"; }
    int ratePerMinute() override { return 30; }    // the most expensive
    int fullRangeKm() override { return 350; }
    int ecoPercent() override { return 5; }        // only 5% discount at a hub
};

// ---------- Hub: a parking and charging place ----------
class Hub {
public:
    int id;              // hub number: 1, 2, 3
    string name;         // for example "University-Hub"
    int capacity;        // how many vehicles can park here at the same time
    // Constructor: stores the three values.
    Hub(int newId, string newName, int newCapacity) {
        id = newId;
        name = newName;
        capacity = newCapacity;
    }
};

// ===== 3. EcoRide users =====
// ---------- User: the PARENT of Rider and Admin ----------
// Riders and admins both have an id, a name and a PIN, so those live here once.
class User {
public:
    int id;              // EcoRide ID, for example 2001
    string name;         // the user's name
    string pin;          // the secret PIN (4 digits, stored as text)
    int failedTries;     // how many wrong PINs were typed in a row

    // Constructor: stores the values and starts with zero wrong tries.
    User(int newId, string newName, string newPin) {
        id = newId;
        name = newName;
        pin = newPin;
        failedTries = 0;
    }
    // The account is locked after 3 wrong PINs.
    bool isLocked() { return failedTries >= 3; }
    // Check the PIN the user typed. Gives back true if it is correct.
    bool checkPin(string typed) {
        if (isLocked()) return false;     // a locked account never opens
        if (typed == pin) {               // correct PIN
            failedTries = 0;              // forgive the old mistakes
            return true;
        }
        failedTries = failedTries + 1;    // wrong PIN: count the mistake
        return false;
    }
};

// A Rider IS a User, plus riding things.
class Rider : public User {
public:
    int bankId;                    // the NexVault bank account linked to this rider
    Wallet wallet;                 // a Rider HAS a Wallet inside it
    long long debtSince = 0;
    bool debtReported = false;
    bool blacklisted;              // true = banned (after a theft)
    bool premium;                  // premium riders get 10% off
    int activeVehicleId;           // 0 means "not riding right now"
    long long rideStart;           // the clock time when the ride began

    // Constructor: first builds the User part, then sets the rider things.
    Rider(int newId, string newName, string newPin, int newBankId) : User(newId, newName, newPin) {
        bankId = newBankId;
        blacklisted = false;       // new riders are not banned
        premium = false;           // and are not premium
        activeVehicleId = 0;       // and are not riding
        rideStart = 0;
    }
};

// An Admin IS a User. It adds nothing new, but it is its own type of user.
class Admin : public User {
public:
    Admin(int newId, string newName, string newPin) : User(newId, newName, newPin) { }
};

// ===== 4. NexVault accounts =====
// ---------- Account: the PARENT of SavingsAccount and CurrentAccount ----------
// A bank account in NexVault.
class Account {
private:                 // private = nobody outside this class can read or change the PIN
    string pin;          // the bank PIN is hidden here

    // The ONLY outside class allowed to see the PIN is AccountSaver (written
    // below). It needs the PIN to write the account into accounts.txt.
    friend class AccountSaver;

public:
    int id;              // bank ID, for example 1000
    string name;         // the owner's name
    int balance;         // rupees in the account

    // Constructor: stores the four values.
    Account(int newId, string newName, string newPin, int newBalance) {
        id = newId;
        name = newName;
        pin = newPin;
        balance = newBalance;
    }
    virtual ~Account() { }

    // The only way for the rest of the program to use the PIN: ask
    // "is this the right PIN?". You get yes or no, never the PIN itself.
    bool checkPin(string typed) { return typed == pin; }
    void setPin(string newPin) { pin = newPin; }

    // Every child must answer these two (polymorphism again):
    virtual string typeName() = 0;          // "savings" or "current"
    virtual bool canTransfer() = 0;         // savings: no, current: yes

    // Put money into the account.
    void putIn(int amount) { balance = balance + amount; }
    // Take money out. Gives back true if it worked.
    bool takeOut(int amount) {
        if (amount <= 0 || amount > balance) return false;   // not allowed
        balance = balance - amount;
        return true;
    }
};

class SavingsAccount : public Account {
public:
    SavingsAccount(int newId, string newName, string newPin, int newBalance)
        : Account(newId, newName, newPin, newBalance) { }
    string typeName() { return "savings"; }
    bool canTransfer() { return false; }    // savings accounts CANNOT send money
};

class CurrentAccount : public Account {
public:
    CurrentAccount(int newId, string newName, string newPin, int newBalance)
        : Account(newId, newName, newPin, newBalance) { }
    string typeName() { return "current"; }
    bool canTransfer() { return true; }     // current accounts CAN send money
};

// ---------- AccountSaver: the friend of Account ----------
// Account wrote "friend class AccountSaver;", so this class may read the
// private PIN. Its only job: write ONE account as ONE line of text.
class AccountSaver {
public:
    void save(ostream& file, Account* a) {
        file << a->typeName() << " " << a->id << " " << a->name << " "
             << a->pin << " " << a->balance << "\n";      // a->pin is allowed HERE only
    }
};

//  PART 2: THE LISTS THE WHOLE PROGRAM USES
//  (Global variables keep the code short. Bigger programs avoid them.)

// ===== 5. Shared data and simulation clock =====
vector<Vehicle*> fleet;        // every vehicle (pointers, so one list holds all types)
vector<Account*> accounts;     // every bank account (savings and current)
vector<Rider> riders;          // every rider
vector<Admin> admins;          // every admin
vector<Hub> hubs;              // every hub
long long nextSecuritySweep = 0;
void runScheduledSweep();
long long clockOffset = 0;     // extra seconds added to the real time (for testing)

// The current time in seconds. It is the real time PLUS clockOffset.
// The admin can push clockOffset forward to pretend that time passed.
long long now() {
    return (long long)time(nullptr) + clockOffset;
}

string readableTime(long long seconds) {
    time_t timestamp = static_cast<time_t>(seconds);
    tm* local = localtime(&timestamp);
    if (local == nullptr) return "unknown time";
    ostringstream text;
    text << put_time(local, "%d %b %Y, %I:%M:%S %p");
    return text.str();
}

// ===== 6. Input validation =====
// Ask a question, return ONE word the user types.
string readWord(string question) {
    cout << CYAN << question << RESET;    // show the question in cyan
    string text;                          // an empty box for the answer
    if (!(cin >> text)) {                 // the input ended, so stop the program
        cout << "\nInput ended. Goodbye.\n";
        exit(0);                          // leave the program right now
    }
    runScheduledSweep();
    return text;                          // give the typed word back
}

// Check that a text contains only digits (0-9) and is not too long.
bool isNumber(string text) {
    if (text.size() == 0 || text.size() > 8) return false;   // empty or too long
    // Look at every character one by one:
    for (int i = 0; i < (int)text.size(); i++) {      // (int) makes the size a normal number
        if (text[i] < '0' || text[i] > '9') return false;    // found a non-digit
    }
    return true;                                      // all characters were digits
}

// Keep asking until the user types a number from low to high.
int readNumber(string question, int low, int high) {
    while (true) {                                    // repeat until we return
        string text = readWord(question);             // ask and read a word
        if (isNumber(text)) {                         // is it made of digits?
            int value = atoi(text.c_str());           // turn the text into a real number
            if (value >= low && value <= high) return value;   // in range: we are done
        }
        // If we reach this line the answer was not good, so we complain and ask again:
        showError("Please type a number from " + to_string(low) + " to " + to_string(high) + ".");
    }
}

// A PIN must be exactly 4 digits.
bool isFourDigits(string text) {
    return text.size() == 4 && isNumber(text);
}

// ===== 7. Lookups, IDs and object creation =====
// ---------- finding things in the lists ----------
// Look for a vehicle with this id. Gives back a pointer to it, or nullptr.
Vehicle* findVehicle(int id) {
    for (int i = 0; i < (int)fleet.size(); i++) {     // check every vehicle
        if (fleet[i]->id == id) return fleet[i];      // found it: give it back
    }
    return nullptr;                                   // not found
}

// Look for a bank account with this id. Gives back a pointer, or nullptr.
Account* findAccount(int id) {
    for (int i = 0; i < (int)accounts.size(); i++) {
        if (accounts[i]->id == id) return accounts[i];
    }
    return nullptr;
}

// Look for a rider with this id. Gives back the position in the list, or -1.
int findRider(int id) {
    for (int i = 0; i < (int)riders.size(); i++) {
        if (riders[i].id == id) return i;
    }
    return -1;                                        // -1 means "not found"
}

// Same for admins.
int findAdmin(int id) {
    for (int i = 0; i < (int)admins.size(); i++) {
        if (admins[i].id == id) return i;
    }
    return -1;
}

// The next free EcoRide ID (one bigger than the biggest ID used so far).
int newUserId() {
    int biggest = 2000;                               // IDs start at 2001
    for (int i = 0; i < (int)riders.size(); i++)
        if (riders[i].id > biggest) biggest = riders[i].id;
    return biggest + 1;
}

// The next free bank ID.
int newAccountId() {
    int biggest = 999;                                // bank IDs start at 1000
    for (int i = 0; i < (int)accounts.size(); i++)
        if (accounts[i]->id > biggest) biggest = accounts[i]->id;
    return biggest + 1;
}

// How many empty parking spots does a hub have?
// (&hub means we look at the real hub, not a copy.)
int freeSlots(Hub& hub) {
    int used = 0;                                     // spots taken so far
    for (int i = 0; i < (int)fleet.size(); i++) {
        if (fleet[i]->hubId == hub.id) used = used + 1;   // this vehicle is parked here
    }
    return hub.capacity - used;                       // spots minus taken spots
}

// ---------- making objects from text read out of a file ----------
// The file only says "Scooter", so we create the right kind of object here.
// "new" creates the object and gives back a pointer to it.
Vehicle* makeVehicle(string type, int id, string model, int battery) {
    if (type == "Scooter") return new Scooter(id, model, battery);
    if (type == "Car") return new Car(id, model, battery);
    if (type == "LuxuryCar") return new LuxuryCar(id, model, battery);
    return nullptr;                                   // unknown type
}

// Same idea for bank accounts.
Account* makeAccount(string type, int id, string name, string pin, int balance) {
    if (type == "savings") return new SavingsAccount(id, name, pin, balance);
    return new CurrentAccount(id, name, pin, balance);
}

//  PART 4: SAVING AND LOADING (file handling)
//  Each line of a file holds one object. Values are separated by spaces,
//  so names and models must be ONE word (no spaces).
//  Files used: vehicles.txt, accounts.txt, riders.txt, admins.txt, clock.txt

// ===== 8. File storage and demo data =====
// Write everything to the files. We call this after every important change,
// so nothing is lost if the program closes.
// Comments start with #. Values below the headings still use whitespace separators.
void skipTableHeader(istream& input) {
    string line;
    while (input.peek() == '#') getline(input, line);
}

vector<string> tableCells(string line) {
    istringstream words(line);
    vector<string> cells;
    string word;
    while (words >> word) cells.push_back(word);
    return cells;
}

void writeTable(const string& filename, string labels, string note, const string& data) {
    vector<vector<string>> rows;
    rows.push_back(tableCells(labels));
    istringstream lines(data);
    string line;
    while (getline(lines, line)) {
        if (!line.empty()) rows.push_back(tableCells(line));
    }
    // Reserve space even when every balance or timestamp is zero.
    vector<int> widths;
    for (const string& label : rows[0]) {
        int width = label.size();
        if (label == "Name") width = 16;
        if (label == "Model") width = 22;
        if (label == "Type") width = 10;
        if (label == "Status") width = 11;
        if (label == "Bank_ID") width = 8;
        if (label == "PIN") width = 4;
        if (label == "Wallet_Rs" || label == "Balance_Rs") width = 11;
        if (label == "Ride_start" || label == "Debt_since") width = 10;
        widths.push_back(width);
    }

    // Keep unusually long values intact and align every row to the same width.
    for (const auto& row : rows) {
        for (size_t i = 0; i < row.size(); i++) {
            if (i == widths.size()) widths.push_back(0);
            if ((int)row[i].size() > widths[i]) widths[i] = row[i].size();
        }
    }
    ofstream file(filename);
    file << "# " << note << "\n";
    for (size_t r = 0; r < rows.size(); r++) {
        file << (r == 0 ? "# " : "  ");
        for (size_t i = 0; i < rows[r].size(); i++)
            file << left << setw(widths[i] + 2) << rows[r][i];
        file << "\n";
    }
}

void saveAll() {
    // ---- vehicles.txt: one line per vehicle ----
    ostringstream vehicleFile;             // open the file for writing
    for (int i = 0; i < (int)fleet.size(); i++) {
        Vehicle* v = fleet[i];                        // v points to the current vehicle
        vehicleFile << v->typeName() << " " << v->id << " " << v->model << " "
                    << v->battery << " " << v->status << " " << v->hubId << " " << v->chargeTick << "\n";
    }

    // ---- accounts.txt: one line per bank account ----
    ostringstream accountFile;
    AccountSaver saver;                               // the friend that may see the PIN
    for (int i = 0; i < (int)accounts.size(); i++) {
        saver.save(accountFile, accounts[i]);         // writes one line per account
    }

    // ---- riders.txt: one line per rider ----
    ostringstream riderFile;
    for (int i = 0; i < (int)riders.size(); i++) {
        Rider& r = riders[i];                         // r is the real rider (no copy)
        riderFile << r.id << " " << r.name << " " << r.pin << " " << r.bankId << " "
                  << r.wallet.getBalance() << " " << r.wallet.isFrozen() << " "
                  << r.blacklisted << " " << r.premium << " " << r.activeVehicleId << " "
                  << r.rideStart << " " << r.failedTries << " " << r.debtSince << " " << r.debtReported << "\n";
    }

    // ---- admins.txt: one line per admin ----
    ostringstream adminFile;
    for (int i = 0; i < (int)admins.size(); i++) {
        adminFile << admins[i].id << " " << admins[i].name << " " << admins[i].pin << " "
                  << admins[i].failedTries << "\n";
    }

    // ---- clock.txt: the extra seconds of the pretend clock ----
    ostringstream clockFile;
    clockFile << clockOffset << " " << nextSecuritySweep << "\n";
    writeTable("clock.txt", "Clock_offset_seconds Next_security_sweep", "Next sweep is a Unix timestamp in simulated time.", clockFile.str());
    writeTable("admins.txt", "Admin_ID Name PIN Failed_PIN_tries", "Failed PIN tries counts consecutive incorrect login attempts.", adminFile.str());
    writeTable("riders.txt", "Rider_ID Name PIN Bank_ID Wallet_Rs Frozen Blacklisted Premium Vehicle_ID Ride_start Failed_PIN_tries Debt_since Complaint_filed", "Flags: 1 = yes, 0 = no. Vehicle ID 0 = no ride. Times are Unix seconds; 0 = unset.", riderFile.str());
    writeTable("accounts.txt", "Account_type Bank_ID Name PIN Balance_Rs", "NexVault bank accounts. Balance is in rupees.", accountFile.str());
    writeTable("vehicles.txt", "Type Vehicle_ID Model Battery_% Status Hub_ID Last_charge_time", "Hub ID: positive = dock, negative = street near hub, 0 = no recorded hub. Time = Unix seconds.", vehicleFile.str());
}

// Read everything back from the files.
// Returns false when there is no save yet (the very first run).
bool loadAll() {
    ifstream vehicleFile("vehicles.txt");             // open the file for reading
    skipTableHeader(vehicleFile);
    if (!vehicleFile) return false;                   // file missing: first run

    // Empty boxes where we put the values read from each line:
    string type, model, status;
    int id, battery, hubId;
    // This reads one line at a time. The loop ends when there are no more lines.
    while (vehicleFile >> type >> id >> model >> battery >> status >> hubId) {
        string extra;
        getline(vehicleFile, extra);  // skip any extra field from older saves
        Vehicle* v = makeVehicle(type, id, model, battery);   // build the right object
        if (v != nullptr) {                                   // only if the type was known
            v->status = status;                               // restore the saved status
            istringstream(extra) >> v->chargeTick;
            v->hubId = hubId;                                 // restore the saved place
            fleet.push_back(v);                               // add it to the list
        }
    }

    // ---- accounts ----
    ifstream accountFile("accounts.txt");
    skipTableHeader(accountFile);
    string name, pin;
    int balance;
    while (accountFile >> type >> id >> name >> pin >> balance) {
        accounts.push_back(makeAccount(type, id, name, pin, balance));
    }

    // ---- riders ----
    ifstream riderFile("riders.txt");
    skipTableHeader(riderFile);
    int bankId, frozen, blacklisted, premium, active, tries;
    long long start;
    while (riderFile >> id >> name >> pin >> bankId >> balance >> frozen >> blacklisted
                     >> premium >> active >> start >> tries) {
        Rider r(id, name, pin, bankId);               // make a rider from the basic values
        r.wallet.setAll(balance, frozen == 1);        // fill the wallet (1 means true)
        r.blacklisted = (blacklisted == 1);
        r.premium = (premium == 1);
        r.activeVehicleId = active;
        r.rideStart = start;
        r.failedTries = tries;
        string extra;
        getline(riderFile, extra);
        istringstream(extra) >> r.debtSince >> r.debtReported;
        riders.push_back(r);                          // add to the list
    }

    // ---- admins ----
    ifstream adminFile("admins.txt");
    skipTableHeader(adminFile);
    while (adminFile >> id >> name >> pin >> tries) {
        Admin a(id, name, pin);
        a.failedTries = tries;
        admins.push_back(a);
    }

    // ---- clock ----
    ifstream clockFile("clock.txt");
    skipTableHeader(clockFile);
    clockFile >> clockOffset;
    clockFile >> nextSecuritySweep; // Optional in older saves.
    return true;                                      // loading worked
}

// Demo data for the very first run.
void makeDemoData() {
    // Six vehicles. "new" makes each one, push_back adds it to the fleet.
    fleet.push_back(new Scooter(1, "Xiaomi-Pro", 90));
    fleet.push_back(new Scooter(2, "Ninebot-Max", 60));
    fleet.push_back(new Car(3, "Nissan-Leaf", 80));
    fleet.push_back(new LuxuryCar(4, "Tesla-S", 95));
    fleet.push_back(new Scooter(5, "City-Go", 10));          // low battery on purpose
    fleet.push_back(new Car(6, "MG-ZS", 70));
    // Park them in the hubs (fleet[0] is the first vehicle in the list).
    fleet[0]->hubId = 1;
    fleet[1]->hubId = 1;
    fleet[2]->hubId = 2;
    fleet[3]->hubId = 2;
    fleet[4]->hubId = 3;
    fleet[5]->hubId = 3;

    // Three bank accounts: id, name, PIN, money.
    accounts.push_back(new CurrentAccount(1000, "Bilal", "4321", 12000));
    accounts.push_back(new CurrentAccount(1001, "Sara", "5555", 8000));
    accounts.push_back(new SavingsAccount(1002, "Hina", "5678", 12000));

    // Two riders and one admin.
    riders.push_back(Rider(2001, "Bilal", "1111", 1000));
    admins.push_back(Admin(2002, "Ayesha", "0000"));
    Rider hina(2003, "Hina", "2222", 1002);           // make Hina first ...
    hina.premium = true;                              // ... then make her premium ...
    riders.push_back(hina);                           // ... then add her to the list
}

// ===== 9. Battery and debt timers =====
// ---------- anti-theft: a ride over 24 hours is a stolen vehicle ----------
// Write a text file that the "police" can read.
void updateCharging(long long current) {
    for (Vehicle* v : fleet) {
        if (v->status != "CHARGING") continue;
        if (v->chargeTick == 0) v->chargeTick = current;
        long long minutes = (current - v->chargeTick) / 60;
        if (minutes <= 0) continue;
        if (minutes >= 100 - v->battery) v->battery = 100;
        else v->battery += (int)minutes;
        v->chargeTick += minutes * 60;
    }
}

void updateWalletDebts(long long current) {
    for (Rider& r : riders) {
        int balance = r.wallet.getBalance();
        if (balance >= 0) {
            r.debtSince = 0;
            r.debtReported = false;
            continue;
        }
        if (r.debtSince == 0) r.debtSince = current;
        long long age = current - r.debtSince;
        if (age >= 24 * 3600 && !r.debtReported) {
            ofstream report("debt_police_report_" + to_string(r.id) + "_" +
                            to_string(r.debtSince) + ".txt");
            report << "EcoRide overdue wallet report\n"
                   << "Rider: " << r.name << " (ID " << r.id << ")\n"
                   << "Amount owed: Rs." << -(long long)balance << "\n"
                   << "The balance has been negative for at least 24 hours.\n";
            report.close();
            if (report) r.debtReported = true;
        }
        if (age >= 48 * 3600) {
            Account* bank = findAccount(r.bankId);
            long long owed = -(long long)balance;
            if (bank != nullptr && bank->balance >= owed) {
                bank->balance -= (int)owed;
                // Only successful automatic collection blocks both linked accounts.
                r.wallet.setAll(0, true);
                r.blacklisted = true;
                r.debtSince = 0;
                r.debtReported = false;
            }
        }
    }
}

void writePendingDebts(long long current) {
    // A rider appears here as soon as a fare makes the wallet negative.
    ostringstream list;
    for (Rider& r : riders) {
        if (r.wallet.getBalance() >= 0) continue;
        long long hours = (current - r.debtSince) / 3600;
        list << "Rider " << r.id << " (" << r.name << "), bank ID " << r.bankId
             << ", owes EcoRide Rs." << -(long long)r.wallet.getBalance()
             << ". Debt started: " << r.debtSince << ". Hours owed: " << hours << ". ";
        if (hours < 24) list << "Complaint due at 24 hours.";
        else if (r.debtReported) list << "Complaint filed.";
        else list << "Complaint pending.";
        if (hours >= 48) list << " Collection pending until the linked bank can cover the full debt.";
        list << "\n";
    }
    if (list.str().empty()) list << "No unpaid EcoRide wallet debts.\n";
    ifstream previous("pending_debt_reports.txt");
    ostringstream saved;
    if (previous) saved << previous.rdbuf();
    previous.close();
    if (saved.str() != list.str()) {
        ofstream output("pending_debt_reports.txt");
        output << list.str();
        output.close();
        if (!output) showError("Could not save pending_debt_reports.txt.");
    }
}

void updateTimedState() {
    long long current = now();
    updateCharging(current);
    updateWalletDebts(current);
    writePendingDebts(current);
}

void refreshTimedState() {
    updateTimedState();
    saveAll();
}

void showDebtWarning(Rider& r) {
    if (r.wallet.getBalance() < 0)
        cout << RED << "You owe EcoRide Rs." << -(long long)r.wallet.getBalance()
             << "." << RESET << "\n";
}

// ===== 10. Vehicle security =====
void writePoliceReport(Rider& r, Vehicle* v, long long hours) {
    string fileName = "police_report_" + to_string(r.id) + ".txt";   // e.g. police_report_2001.txt
    ofstream out(fileName);                           // create / open the file
    out << "ECORIDE POLICE REPORT\n";
    out << "=====================\n";
    out << "Generated    : " << readableTime(now()) << "\n";
    out << "Rider        : " << r.name << " (ID " << r.id << ", bank ID " << r.bankId << ")\n";
    out << "Vehicle      : " << v->typeName() << " " << v->model << " (ID " << v->id << ")\n";
    out << "Ride started : " << readableTime(r.rideStart) << "\n";
    out << "Hours out    : " << hours << "\n";
    out << "Wallet       : frozen\n";
    out << "Account      : blacklisted\n";
    out << "NexVault     : frozen\n";
    out << "Reason       : vehicle not returned within 24 hours\n";
    cout << "Police report written to " << fileName << "\n";
}

// Checks every rider. Returns how many were flagged.
int securitySweep(long long checkTime = now()) {
    int flagged = 0;                                  // how many thieves we found
    for (int i = 0; i < (int)riders.size(); i++) {    // look at every rider
        Rider& r = riders[i];
        // Skip riders who are not riding, or who were already caught:
        if (r.activeVehicleId == 0) continue;
        Vehicle* active = findVehicle(r.activeVehicleId);
        if (active == nullptr || active->status == "MISSING") continue;
        // How many whole hours has this ride lasted?
        long long hours = (checkTime - r.rideStart) / 3600;
        if (hours < 24) continue;                     // less than 24 hours: fine

        // 24 hours or more: this is a theft.
        r.wallet.freeze();                            // block the wallet
        r.blacklisted = true;                         // ban the rider
        cout << BOLD << RED << "*** SECURITY ALERT: " << r.name
             << " kept a vehicle over 24 hours. Wallet and linked NexVault account frozen. ***" << RESET << "\n";
        active->status = "MISSING";
        active->hubId = 0;
        writePoliceReport(r, active, hours);
        flagged = flagged + 1;                        // count this thief
    }
    return flagged;
}

void runScheduledSweep() {
    const long long interval = 12 * 3600;
    long long current = now();
    if (nextSecuritySweep == 0) nextSecuritySweep = current;
    if (current < nextSecuritySweep) return;
    // Check the latest elapsed boundary, including time spent outside the app.
    long long lastDue = nextSecuritySweep + (current - nextSecuritySweep) / interval * interval;
    nextSecuritySweep = lastDue + interval;
    securitySweep(lastDue);
    saveAll();
}

// ===== 11. Fleet display and rides =====
// ---------- showing things ----------
// Where is this vehicle? Gives back a readable place name.
string placeName(Vehicle* v) {
    if (v->status == "IN-USE") return "On a ride";
    if (v->status == "MISSING") return "Unknown";
    if (v->hubId == 0) return "Street";
    // Find the hub with the same id and use its name:
    for (int i = 0; i < (int)hubs.size(); i++) {
        if (hubs[i].id == v->hubId) return hubs[i].name;
        if (-hubs[i].id == v->hubId) return "Street near " + hubs[i].name;
    }
    return "Street";
}

// Show every vehicle as a small card, and then the hubs.
void showVehicles() {
    title("VEHICLES");
    for (int i = 0; i < (int)fleet.size(); i++) {
        Vehicle* v = fleet[i];                        // the vehicle we are showing now
        cout << BOLD << v->id << ". " << v->typeName() << RESET << "\n";   // "1. Scooter"
        cout << "   MODEL  : " << v->model << "\n";
        cout << "   PLACE  : " << placeName(v) << "\n";
        cout << "   BATT   : " << colorBattery(v->battery) << "\n";        // coloured percent
        cout << "   RANGE  : " << v->rangeKm() << "km\n";
        cout << "   Rs/MIN : Rs." << v->ratePerMinute() << "\n";
        cout << "   STATUS : " << colorStatus(v->status) << "\n\n";         // coloured status
    }
    line();
    cout << BOLD << "Hubs:" << RESET << "\n";
    for (int i = 0; i < (int)hubs.size(); i++) {
        cout << "  " << hubs[i].id << ". " << hubs[i].name << "  free slots: "
             << GREEN << freeSlots(hubs[i]) << RESET << " of " << hubs[i].capacity << "\n";
    }
    line();
}

// ---------- the ride ----------
// A rider picks a vehicle and starts a ride.
void startRide(Rider& r) {
    showVehicles();                                   // show what can be rented
    int id = readNumber("Vehicle ID (0 = cancel): ", 0, 99999);
    if (id == 0) return;                              // 0 means "never mind"
    Vehicle* v = findVehicle(id);                     // look for the vehicle
    if (v == nullptr) { showError("No such vehicle."); return; }

    // Check all the rules. Each check stops the ride if it fails:
    if (r.wallet.isFrozen())              { showError("Your wallet is frozen."); return; }

    refreshTimedState();
    if (r.wallet.getBalance() < 50) { showError("Your wallet needs at least Rs.50. Add money first."); return; }
    if (!v->canRent()) {
        showError("That vehicle cannot be rented (it must be AVAILABLE with at least 15% or CHARGING above 50%).");
        return;
    }

    // All rules passed: start the ride.
    v->status = "IN-USE";                             // the vehicle is now being used
    v->hubId = 0;                                     // it left its hub
    r.activeVehicleId = v->id;                        // the rider remembers which vehicle
    r.rideStart = now();                              // and when the ride began
    saveAll();                                        // save to the files
    showSuccess("Ride started on " + v->typeName() + " " + v->model + ". Drive safe!");
}

// Keep the pickup battery until the rider reports the remaining charge.
void driveRide() {
    int minutes = readNumber("Minutes to drive (1-120): ", 1, 120);
    clockOffset = clockOffset + minutes * 60;
    cout << "You drove " << minutes << " minutes.\n";
    runScheduledSweep();                            // long rides can be flagged as theft
    saveAll();
}

// End the ride: park the vehicle, make the bill, print the receipt.
void endRide(Rider& r) {
    Vehicle* v = findVehicle(r.activeVehicleId);

    int hubId = 0;
    bool docked = false;
    while (true) {
        cout << CYAN << "Where do you park?" << RESET << "\n";
        for (int i = 0; i < (int)hubs.size(); i++)
            menuItem(i + 1, hubs[i].name);
        menuItem(0, "Cancel return");
        int choice = readNumber("Choose: ", 0, (int)hubs.size());
        if (choice == 0) return;

        Hub& hub = hubs[choice - 1];
        int slots = freeSlots(hub);
        cout << hub.name << "\n";
        menuItem(1, "Dock at charging station (" + to_string(slots) + " of " +
                    to_string(hub.capacity) + " slots free)");
        menuItem(2, "Leave on street (no Eco-Drop discount)");
        menuItem(0, "Choose another location");
        int parking = readNumber("Choose: ", 0, 2);
        if (parking == 0) continue;
        if (parking == 1 && slots <= 0) {
            showError("Station full. Choose another station or street parking.");
            continue;
        }
        hubId = hub.id;
        docked = (parking == 1);
        break;
    }

    int minutes = (int)((now() - r.rideStart) / 60);
    if (minutes < 1) minutes = 1;

    int pickupBattery = v->battery;
    int remaining = readNumber("Remaining battery (0-" + to_string(pickupBattery) + "%): ",
                               0, pickupBattery);
    if (v == nullptr || v->status != "IN-USE") { showError("This ride cannot be returned."); return; }
    if (v == nullptr || v->status != "IN-USE") { showError("This ride is no longer active."); return; }
    if (docked) {
        v->hubId = hubId;
        v->battery = remaining;
        v->chargeTick = now();
        v->status = "CHARGING";
    } else {
        v->hubId = -hubId;   // remember the location without occupying a dock
        v->battery = remaining;
        v->updateParkedStatus();
    }
    string place = placeName(v);

    // ---- The bill ----
    int baseFare = minutes * v->ratePerMinute();           // minutes x price per minute
    int fare = baseFare;                                   // the price we will reduce
    int ecoSaving = 0;                                     // money saved by Eco-Drop
    int premiumSaving = 0;                                 // money saved by premium
    if (docked) {                                          // Eco-Drop: reward for parking at a hub
        ecoSaving = fare * v->ecoPercent() / 100;
        fare = fare - ecoSaving;
    }
    if (r.premium) {                                       // premium riders get 10% off what is left
        premiumSaving = fare * 10 / 100;
        fare = fare - premiumSaving;
    }
    r.wallet.chargeFare(fare);
    updateTimedState();
    showDebtWarning(r);

    // ---- The receipt ----
    cout << "\n" << CYAN << "+----------------------------------+" << RESET << "\n";
    cout << CYAN << "|" << RESET << BOLD << "         ECORIDE RECEIPT          " << RESET << CYAN << "|" << RESET << "\n";
    cout << CYAN << "+----------------------------------+" << RESET << "\n";
    cout << "Rider    : " << r.name << "\n";
    cout << "Vehicle  : " << v->typeName() << " " << v->model << "\n";
    cout << "Time     : " << minutes << " min\n";
    cout << "Drop-off : " << place << "\n";
    cout << "Battery at return    : " << colorBattery(remaining) << "\n";
    cout << "Base fare            : Rs." << baseFare << "\n";
    if (docked) cout << GREEN << "Eco-Drop (" << v->ecoPercent() << "% off)   : -Rs." << ecoSaving << RESET << "\n";
    if (r.premium) cout << MAGENTA << "Premium (10% off)    : -Rs." << premiumSaving << RESET << "\n";
    cout << BOLD << YELLOW << "TOTAL                : Rs." << fare << RESET << "\n";
    cout << CYAN << "+----------------------------------+" << RESET << "\n";

    // The ride is over: the rider is free again.
    r.activeVehicleId = 0;
    r.rideStart = 0;
    saveAll();
}

// ===== 12. Wallet transfers =====
// ---------- wallet: moving money between the bank and the wallet ----------
// Bank -> wallet.
void addMoneyFromBank(Rider& r) {
    int amount = readNumber("Amount to add (Rs.100 to Rs.20000): ", 100, 20000);
    string bankPin = readWord("Bank PIN: ");
    Account* bank = findAccount(r.bankId);            // the rider's bank account
    // Check the deadline after input, before moving money.
    refreshTimedState();
    if (r.wallet.isFrozen())            { showError("Your wallet is frozen."); return; }
    if (bank == nullptr)                { showError("Bank account not found."); return; }
    if (!bank->checkPin(bankPin))       { showError("Wrong bank PIN."); return; }
    if (bank->balance < amount)         { showError("Not enough money in your bank account."); return; }
    // Everything is fine: move the money.
    bank->takeOut(amount);                            // less in the bank
    r.wallet.Deposit(amount);
    updateTimedState();
    saveAll();
    showSuccess("Done. Rs." + to_string(amount) + " moved from the bank to your wallet.");
}

// Wallet -> bank.
void refundToBank(Rider& r) {
    int amount = readNumber("Amount to send back to the bank: ", 1, 1000000);
    string bankPin = readWord("Bank PIN: ");
    Account* bank = findAccount(r.bankId);
    if (bank == nullptr)                { showError("Bank account not found."); return; }
    if (!bank->checkPin(bankPin))       { showError("Wrong bank PIN."); return; }
    refreshTimedState();
    if (r.wallet.isFrozen()) { showError("Your wallet is frozen."); return; }
    if (!r.wallet.Withdraw(amount))    { showError("Not enough money in your wallet."); return; }
    bank->putIn(amount);                              // the bank receives the money
    saveAll();
    showSuccess("Done. Rs." + to_string(amount) + " moved from your wallet to the bank.");
}

// The wallet screen with its small menu.
void walletMenu(Rider& r) {
    while (true) {                                    // stay here until the rider chooses Back
        Account* bank = findAccount(r.bankId);
        int bankMoney = 0;
        if (bank != nullptr) bankMoney = bank->balance;
        line();
        cout << BOLD << "WALLET: " << RESET << YELLOW << "Rs." << r.wallet.getBalance() << RESET
             << "     " << BOLD << "BANK: " << RESET << YELLOW << "Rs." << bankMoney << RESET << "\n";
        menuItem(1, "Add money from bank");
        menuItem(2, "Send money back to bank");
        menuItem(0, "Back");
        int choice = readNumber("Choose: ", 0, 2);
        if (choice == 0) return;                      // leave the wallet screen
        if (choice == 1) addMoneyFromBank(r);
        if (choice == 2) refundToBank(r);
    }
}

// ===== 13. Rider requests and account menu =====
// The menu a rider sees after logging in.
void requestAdmin(const Rider& r) {
    cout << "Message to admin (one line): ";
    cin.ignore(numeric_limits<streamsize>::max(), '\n');
    string message;
    if (!getline(cin, message) || message.find_first_not_of(" \t\r") == string::npos) {
        showError("Enter a message first.");
        return;
    }
    ofstream file("admin_requests.txt", ios::app);
    file << "Time: " << now() << " | Rider ID: " << r.id << " | Name: " << r.name
         << "\n" << message << "\n\n";
    file.close();
    if (file) showSuccess("Request saved for the admin.");
    else showError("Could not save the request.");
}

bool deleteRiderAccount(Rider& r) {
    if (r.activeVehicleId != 0) {
        showError("End your current ride before deleting your EcoRide account.");
        return false;
    }
    if (r.wallet.getBalance() != 0) {
        showError("Your wallet balance must be Rs.0 to delete your EcoRide account.");
        return false;
    }
    int position = findRider(r.id);
    if (position < 0) return false;
    riders.erase(riders.begin() + position);
    saveAll();
    showSuccess("EcoRide account deleted.");
    return true;
}

void riderMenu(Rider& r) {
    while (true) {                                    // repeat until the rider logs out
        // Every time the menu shows, check for thieves first.
        runScheduledSweep();
        refreshTimedState();
        showDebtWarning(r);
        if (r.blacklisted) {
            showError("Riding suspended. Request admin review to restore rental access.");
            if (!r.wallet.isFrozen()) menuItem(5, "Add money from bank");
            menuItem(7, "Request Admin");
            menuItem(0, "Log out");
            int action = readNumber("Choose: ", 0, 7);
            if (action == 0) return;
            if (action == 7) requestAdmin(r);
            else if (action == 5 && !r.wallet.isFrozen()) addMoneyFromBank(r);
            else showError("Choose one of the displayed options.");
            continue;
        }
        line();
        cout << BOLD << "RIDER: " << RESET << GREEN << r.name << RESET
             << "      " << BOLD << "Wallet: " << RESET << YELLOW << "Rs." << r.wallet.getBalance() << RESET << "\n";
        // If the rider is riding, show the ride information.
        if (r.activeVehicleId != 0) {
            Vehicle* v = findVehicle(r.activeVehicleId);
            int minutes = (int)((now() - r.rideStart) / 60);
            cout << YELLOW << "ACTIVE RIDE: " << v->typeName() << " " << v->model << ", " << minutes
                 << " min so far, battery at pickup " << RESET << colorBattery(v->battery) << "\n";
        }
        line();
        menuItem(1, "Show vehicles");
        menuItem(2, "Start ride");
        menuItem(3, "Drive");
        menuItem(4, "End ride");
        menuItem(5, "Wallet");
        menuItem(6, "Delete account");
        menuItem(7, "Request Admin");
        menuItem(0, "Log out");
        int choice = readNumber("Choose: ", 0, 7);
        refreshTimedState();
        if (r.blacklisted) { showError("EcoRide account suspended."); return; }
        if (choice == 0) return;                      // log out: leave this menu
        if (choice == 1) showVehicles();
        if (choice == 2) {
            // A rider can only have ONE ride at a time.
            if (r.activeVehicleId != 0) showError("You already have a ride. End it first.");
            else startRide(r);
        }
        if (choice == 3) {
            if (r.activeVehicleId == 0) showError("You are not riding right now.");
            else driveRide();
        }
        if (choice == 4) {
            if (r.activeVehicleId == 0) showError("You are not riding right now.");
            else endRide(r);
        }
        if (choice == 5) walletMenu(r);
        if (choice == 6 && deleteRiderAccount(r)) return;
        if (choice == 7) requestAdmin(r);
    }
}

// ===== 14. Fleet administration and reports =====
// ADMIN: add a new vehicle to the fleet.
void addVehicle() {
    cout << "1. Scooter   2. Car   3. LuxuryCar\n";
    int kind = readNumber("Type: ", 1, 3);
    string model = readWord("Model (one word): ");
    int battery = readNumber("Battery percent: ", 0, 100);
    // Find the next free vehicle id:
    int id = 1;
    for (int i = 0; i < (int)fleet.size(); i++)
        if (fleet[i]->id >= id) id = fleet[i]->id + 1;
    // Create the right kind of vehicle:
    if (kind == 1) fleet.push_back(new Scooter(id, model, battery));
    if (kind == 2) fleet.push_back(new Car(id, model, battery));
    if (kind == 3) fleet.push_back(new LuxuryCar(id, model, battery));
    saveAll();
    showSuccess("Added vehicle " + to_string(id) + " on the street.");
}

// ADMIN: set a vehicle battery level.
void changeBattery() {
    showVehicles();
    int id = readNumber("Vehicle ID to change battery: ", 1, 99999);
    Vehicle* v = findVehicle(id);
    if (v == nullptr) { showError("No such vehicle."); return; }
    // A vehicle that is out on the road cannot be charged.
    if (v->status == "IN-USE" || v->status == "MISSING") { showError("That vehicle is not here."); return; }
    v->battery = readNumber("New battery percentage: ", 0, 100);
    if (v->status == "CHARGING") v->chargeTick = now();
    else if (v->status == "AVAILABLE") v->updateParkedStatus();
    saveAll();
    showSuccess("Vehicle " + to_string(id) + " battery updated.");
}

// ADMIN: every detail of every vehicle (all of vehicles.txt, plus extra facts).
void showFleet() {
    // ---- Step 1: count things ----
    int total = (int)fleet.size();
    int scooters = 0, cars = 0, luxuryCars = 0;                 // how many of each type
    int charging = 0;
    int available = 0, inUse = 0, maintenance = 0, missing = 0; // how many with each status
    int lowBattery = 0, batterySum = 0;

    for (int i = 0; i < total; i++) {                 // go through every vehicle
        Vehicle* v = fleet[i];
        if (v->typeName() == "Scooter") scooters = scooters + 1;
        if (v->typeName() == "Car") cars = cars + 1;
        if (v->typeName() == "LuxuryCar") luxuryCars = luxuryCars + 1;
        if (v->status == "CHARGING") charging++;
        if (v->status == "AVAILABLE") available = available + 1;
        if (v->status == "IN-USE") inUse = inUse + 1;
        if (v->status == "MAINTENANCE") maintenance = maintenance + 1;
        if (v->status == "MISSING") missing = missing + 1;
        if (v->battery < 15) lowBattery = lowBattery + 1;
        batterySum = batterySum + v->battery;         // add up all batteries (for the average)
    }

    // ---- Step 2: print the summary ----
    title("FLEET REPORT");
    cout << "Total vehicles          : " << BOLD << total << RESET << "\n";
    cout << "   Scooters             : " << scooters << "\n";
    cout << "   Cars                 : " << cars << "\n";
    cout << "   Luxury cars          : " << luxuryCars << "\n";
    cout << "Status " << GREEN << "AVAILABLE" << RESET << "        : " << available << "\n";
    cout << "Status " << CYAN << "CHARGING" << RESET << "         : " << charging << "\n";
    cout << "Status " << YELLOW << "IN-USE" << RESET << "           : " << inUse << "\n";
    cout << "Status " << RED << "MAINTENANCE" << RESET << "      : " << maintenance << "\n";
    cout << "Status " << RED << "MISSING" << RESET << "          : " << missing << "\n";
    cout << "Low battery (under 15%) : " << RED << lowBattery << RESET << "\n";
    if (total > 0) cout << "Average battery         : " << colorBattery(batterySum / total) << "\n";
    line();

    // ---- Step 3: print every vehicle with all its details ----
    for (int i = 0; i < total; i++) {
        Vehicle* v = fleet[i];
        cout << BOLD << "Vehicle " << (i + 1) << " of " << total << RESET << "\n";
        cout << "   ID             : " << v->id << "\n";
        cout << "   TYPE           : " << v->typeName() << "\n";
        cout << "   MODEL          : " << v->model << "\n";
        cout << "   BATTERY        : " << colorBattery(v->battery) << "\n";
        cout << "   STATUS         : " << colorStatus(v->status) << "\n";
        cout << "   HUB ID         : " << v->hubId;
        if (v->hubId < 0) cout << "  (nearby street, no dock)";
        if (v->hubId == 0) cout << "  (no dock)";
        cout << "\n";
        cout << "   PLACE          : " << placeName(v) << "\n";
        cout << "   RANGE          : " << v->rangeKm() << "km (full battery: " << v->fullRangeKm() << "km)\n";
        cout << "   PRICE          : Rs." << v->ratePerMinute() << " per minute\n";
        cout << "   ECO-DROP       : " << v->ecoPercent() << "% off when parked at a hub\n";
        cout << "   CAN BE RENTED  : " << colorYesNo(v->canRent(), true) << "\n";

        // Who is riding it right now? Look through all riders.
        string rider = "nobody";
        for (int j = 0; j < (int)riders.size(); j++) {
            if (riders[j].activeVehicleId == v->id)
                rider = riders[j].name + " (ID " + to_string(riders[j].id) + ")";
        }
        cout << "   RIDDEN BY      : " << rider << "\n\n";
    }
    line();
}

// ADMIN: every detail of every rider (all of riders.txt, in words).
// The PIN is shown because everything in riders.txt was asked for.
// Real systems never show PINs to anybody.
void showRiders() {
    // ---- Step 1: count things ----
    int total = (int)riders.size();
    int premiumCount = 0, frozenCount = 0, blacklistedCount = 0, ridingCount = 0;
    for (int i = 0; i < total; i++) {
        if (riders[i].premium) premiumCount = premiumCount + 1;
        if (riders[i].wallet.isFrozen()) frozenCount = frozenCount + 1;
        if (riders[i].blacklisted) blacklistedCount = blacklistedCount + 1;
        if (riders[i].activeVehicleId != 0) ridingCount = ridingCount + 1;
    }

    // ---- Step 2: print the summary ----
    title("RIDER REPORT");
    cout << "Total riders        : " << BOLD << total << RESET << "\n";
    cout << "Premium riders      : " << MAGENTA << premiumCount << RESET << "\n";
    cout << "Riding right now    : " << YELLOW << ridingCount << RESET << "\n";
    cout << "Frozen wallets      : " << RED << frozenCount << RESET << "\n";
    cout << "Blacklisted riders  : " << RED << blacklistedCount << RESET << "\n";
    line();

    // ---- Step 3: print every rider with all the details ----
    for (int i = 0; i < total; i++) {
        Rider& r = riders[i];
        cout << BOLD << "Rider " << (i + 1) << " of " << total << RESET << "\n";
        cout << "   ID               : " << r.id << "\n";
        cout << "   NAME             : " << r.name << "\n";
        cout << "   PIN              : " << r.pin << "\n";
        cout << "   BANK ID          : " << r.bankId << "\n";
        cout << "   WALLET           : " << YELLOW << "Rs." << r.wallet.getBalance() << RESET << "\n";
        cout << "   WALLET FROZEN    : " << colorYesNo(r.wallet.isFrozen(), false) << "\n";
        cout << "   BLACKLISTED      : " << colorYesNo(r.blacklisted, false) << "\n";
        cout << "   PREMIUM          : " << colorYesNo(r.premium, true) << "\n";

        if (r.activeVehicleId == 0) {                 // not riding
            cout << "   ACTIVE VEHICLE   : none\n";
            cout << "   RIDE STARTED     : not riding\n";
        } else {                                      // riding right now
            Vehicle* v = findVehicle(r.activeVehicleId);
            cout << "   ACTIVE VEHICLE   : " << r.activeVehicleId;
            if (v != nullptr) cout << "  (" << v->typeName() << " " << v->model << ")";
            cout << "\n";
            cout << "   RIDE STARTED     : " << readableTime(r.rideStart) << "\n";
        }
        cout << "   FAILED PIN TRIES : " << r.failedTries << "  (locked at 3: " << colorYesNo(r.isLocked(), false) << ")\n\n";
    }
    line();
}

// ===== 15. Rider administration =====
// ADMIN: turn a normal rider into a premium rider.
void upgradeRider() {
    int id = readNumber("EcoRide rider ID (0 to cancel): ", 0, 99999999);
    if (id == 0) return;                              // 0 means "never mind"

    int pos = findRider(id);                          // where is this rider in the list?
    if (pos == -1) {                                  // -1 means not found
        showError("No such rider.");
        return;
    }
    if (riders[pos].premium) {                        // already premium: nothing to do
        cout << riders[pos].name << " is already a premium rider.\n";
        return;
    }

    riders[pos].premium = true;                       // upgrade!
    saveAll();
    showSuccess(riders[pos].name + " is now a premium rider.");
}

bool hasMissingVehicle(const Rider& r) {
    Vehicle* v = findVehicle(r.activeVehicleId);
    return v != nullptr && v->status == "MISSING";
}

void manageRider() {
    int id = readNumber("Rider ID: ", 1, 99999999);
    int index = findRider(id);
    if (index < 0) { showError("Rider not found."); return; }
    Rider& r = riders[index];
    if (hasMissingVehicle(r)) {
        showError("This rider has a missing vehicle (ID " + to_string(r.activeVehicleId) +
                  "). Record its return with Vehicle Found before managing this account.");
        return;
    }
    menuItem(1, "Block rider wallet");
    menuItem(2, "Unblock rider wallet");
    menuItem(3, "Blacklist rider and freeze linked bank account");
    menuItem(4, "Remove from blacklist");
    menuItem(5, "Reset PIN tries");
    menuItem(0, "Cancel");
    int choice = readNumber("Choose: ", 0, 5);
    if (choice == 0) return;
    // A scheduled sweep can flag the ride while the admin enters a choice.
    if (hasMissingVehicle(r)) {
        showError("Record Vehicle Found before managing this rider.");
        return;
    }
    if (choice == 1) r.wallet.freeze();
    if (choice == 2) {
        if (r.blacklisted) { showError("Remove the rider from the blacklist first."); return; }
        r.wallet.setAll(r.wallet.getBalance(), false);
    }
    if (choice == 3) {
        r.blacklisted = true;
        r.wallet.freeze();
    }
    if (choice == 4) r.blacklisted = false;
    if (choice == 5) r.failedTries = 0;
    saveAll();
    showSuccess("Rider updated.");
}

// ===== 16. Maintenance and recovery =====
void runMaintenance() {
    int serviced = 0;
    for (Vehicle* v : fleet) {
        if (v->status != "MAINTENANCE") continue;
        v->battery = 100;
        v->status = "AVAILABLE";
        serviced++;
    }
    saveAll();
    showSuccess(to_string(serviced) + " vehicle(s) serviced.");
}

void vehicleFound() {
    int id = readNumber("Missing vehicle ID: ", 1, 99999);
    long long foundAt = now();
    Vehicle* v = findVehicle(id);
    if (v == nullptr) { showError("No such vehicle."); return; }
    if (v->status != "MISSING") { showError("This vehicle is not missing."); return; }
    vector<int> openStations;
    for (Hub& hub : hubs) {
        if (freeSlots(hub) > 0) openStations.push_back(hub.id);
    }
    bool docked = !openStations.empty();
    int location = 0;
    if (docked) location = openStations[rand() % openStations.size()];
    else if (!hubs.empty()) location = -hubs[rand() % hubs.size()].id;
    for (Rider& r : riders) {
        if (r.activeVehicleId != id) continue;
        if (r.rideStart <= 0 || r.rideStart > foundAt) {
            showError("Invalid ride start time. Recovery was not saved.");
            return;
        }
        long long minutes = (foundAt - r.rideStart) / 60;
        if (minutes < 1) minutes = 1;
        long long fare = minutes * v->ratePerMinute();
        if (r.premium) fare -= fare / 10;
        if (fare > numeric_limits<int>::max() ||
            r.wallet.getBalance() - fare < numeric_limits<int>::min()) {
            showError("Fare exceeds the supported wallet range.");
            return;
        }
        r.wallet.chargeFare((int)fare);
        r.wallet.setAll(r.wallet.getBalance(), false);
        r.blacklisted = true; // May repay or request review, but cannot rent.
        cout << "Rider " << r.name << " (ID " << r.id << "), start " << readableTime(r.rideStart)
             << ", found " << readableTime(foundAt) << ", " << minutes << " minutes, fare Rs."
             << fare << ", wallet Rs." << r.wallet.getBalance() << "\n";
        r.activeVehicleId = 0;
        r.rideStart = 0;
        break;
    }
    v->status = docked ? "CHARGING" : "MAINTENANCE";
    v->battery = 0;
    v->hubId = location;
    v->chargeTick = docked ? foundAt : 0;
    refreshTimedState();
    if (!docked) showSuccess("Vehicle found. " + placeName(v) + ", 0% battery, Maintenance.");
    else showSuccess("Vehicle found. Charging at " + placeName(v) + " from 0%.");
}

// ===== 17. EcoRide administrator menu =====
// The menu an admin sees after logging in.
void adminMenu(Admin& a) {
    while (true) {                                    // repeat until the admin logs out
        title("ECORIDE ADMIN  |  " + a.name);
        menuItem(1, "Show vehicles");
        menuItem(2, "Show fleet (all vehicle data)");
        menuItem(3, "Add vehicle");
        menuItem(4, "Move the clock forward (hours)");
        menuItem(5, "Security sweep (also runs every 12 hours)");
        menuItem(6, "Change battery");
        menuItem(7, "Show riders (all rider data)");
        menuItem(8, "Upgrade rider to premium");
        menuItem(9, "Manage rider");
        menuItem(10, "Maintenance");
        menuItem(11, "Vehicle Found");
        menuItem(0, "Log out");
        int choice = readNumber("Choose: ", 0, 11);

        if (choice == 0) return;                      // log out
        refreshTimedState();
        if (choice == 1) showVehicles();
        if (choice == 2) showFleet();
        if (choice == 3) addVehicle();
        if (choice == 4) {
            // Pretend that time passes (useful to test the 24-hour theft rule).
            int hours = readNumber("Hours to move forward (1-72): ", 1, 72);
            clockOffset = clockOffset + hours * 3600;     // hours -> seconds
            runScheduledSweep();
            refreshTimedState();
            cout << "The clock moved forward " << hours << " hours.\n";
        }
        if (choice == 5) {
            int flagged = securitySweep();
            cout << flagged << " rider(s) flagged.\n";
            saveAll();
        }
        if (choice == 6) changeBattery();
        if (choice == 7) showRiders();
        if (choice == 8) upgradeRider();
        if (choice == 9) manageRider();
        if (choice == 10) runMaintenance();
        if (choice == 11) vehicleFound();
    }
}

// ===== 18. EcoRide registration and login =====
// ---------- ecoRide: create account and login ----------
// A new rider registers. They must own a NexVault bank account.
void createRiderAccount() {
    cout << "To register you need a NexVault bank account.\n";
    string name = readWord("Your name (one word): ");
    string pin = readWord("Choose a 4-digit EcoRide PIN: ");
    if (!isFourDigits(pin)) { showError("The PIN must be exactly 4 digits."); return; }
    int bankId = readNumber("NexVault bank ID: ", 1, 99999999);
    string bankPin = readWord("NexVault bank PIN: ");

    // Check that the bank account really exists and the PIN is right.
    Account* bank = findAccount(bankId);
    if (bank == nullptr || !bank->checkPin(bankPin)) {        // this is the "KYC" check
        showError("Bank ID and PIN do not match. Account not created.");
        return;
    }
    // One bank account can be linked to only ONE rider.
    for (int i = 0; i < (int)riders.size(); i++) {
        if (riders[i].bankId == bankId) {
            showError("That bank account is already linked to a rider.");
            return;
        }
    }
    int id = newUserId();                                     // get a free EcoRide ID
    riders.push_back(Rider(id, name, pin, bankId));           // create and add the rider
    saveAll();
    showSuccess("Account created! Your EcoRide ID is " + to_string(id));
}

// Log in as a rider or as an admin.
void ecoRideLogin() {
    int id = readNumber("EcoRide ID: ", 1, 99999999);
    string pin = readWord("PIN: ");

    // ---- Is it a rider? ----
    int r = findRider(id);
    if (r >= 0) {                                             // found a rider with this id
        if (riders[r].isLocked()) { showError("Account locked after 3 wrong PINs. Ask an admin."); return; }
        if (!riders[r].checkPin(pin)) {                       // wrong PIN
            saveAll();                                        // save the wrong-try counter
            showError("Wrong ID or PIN.");
            return;
        }
        saveAll();
        riderMenu(riders[r]);                                 // correct: open the rider menu
        saveAll();
        return;
    }
    // ---- Is it an admin? ----
    int a = findAdmin(id);
    if (a >= 0) {
        if (admins[a].isLocked()) { showError("Account locked after 3 wrong PINs."); return; }
        if (!admins[a].checkPin(pin)) {
            saveAll();
            showError("Wrong ID or PIN.");
            return;
        }
        saveAll();
        adminMenu(admins[a]);                                 // correct: open the admin menu
        saveAll();
        return;
    }
    // Nobody has this id.
    showError("Wrong ID or PIN.");
}

// The first EcoRide screen: login or create an account.
void ecoRideApp() {
    while (true) {
        title("ECORIDE");
        menuItem(1, "Login");
        menuItem(2, "Create account");
        menuItem(0, "Back");
        int choice = readNumber("Choose: ", 0, 2);
        if (choice == 0) return;                      // back to the app list
        if (choice == 1) ecoRideLogin();
        if (choice == 2) createRiderAccount();
    }
}

// ===== 19. NexVault customer operations =====
// ---------- NexVault: the bank ----------
// Send money to another account.
// The saved rider blacklist also controls the linked bank account.
bool bankAccountFrozen(int bankId) {
    for (int i = 0; i < (int)riders.size(); i++) {
        if (riders[i].bankId == bankId && riders[i].blacklisted) return true;
    }
    return false;
}

// Check again after input because an open ride can reach 24 hours while waiting.
bool canUseBank(Account* account) {
    refreshTimedState();
    runScheduledSweep();
    if (bankAccountFrozen(account->id)) {
        showError("NexVault account frozen. The linked EcoRide rider is blacklisted.");
        return false;
    }
    return true;
}

void transferMoney(Account* me) {
    // canTransfer() is a virtual function: a savings account answers false,
    // a current account answers true. That is polymorphism at work.
    if (!me->canTransfer()) {
        showError("Savings accounts cannot transfer money.");
        return;
    }
    int otherId = readNumber("Receiver bank ID: ", 1, 99999999);
    Account* other = findAccount(otherId);
    if (other == nullptr) { showError("Account not found."); return; }
    if (other == me) { showError("You cannot send money to yourself."); return; }
    if (!other->canTransfer()) { showError("The receiver must have a current account."); return; }
    int amount = readNumber("Amount: ", 1, 1000000);
    if (!canUseBank(me)) return;
    if (bankAccountFrozen(otherId)) {
        showError("The receiver's NexVault account is frozen.");
        return;
    }
    if (!me->takeOut(amount)) { showError("Not enough money."); return; }   // take it from me ...
    other->putIn(amount);                                                  // ... and give it to them
    saveAll();
    showSuccess("Sent Rs." + to_string(amount) + " to " + other->name + ".");
}

// The menu of a bank customer.
void bankCustomerMenu(Account* me) {
    while (true) {
        refreshTimedState();
        for (Rider& r : riders) {
            if (r.bankId == me->id) showDebtWarning(r);
        }
        if (!canUseBank(me)) return;
        line();
        cout << BOLD << "NEXVAULT: " << RESET << GREEN << me->name << RESET
             << "  (" << me->typeName() << " account)\n";
        line();
        menuItem(1, "Check balance");
        menuItem(2, "Deposit");
        menuItem(3, "Withdraw");
        menuItem(4, "Transfer");
        menuItem(0, "Log out");
        int choice = readNumber("Choose: ", 0, 4);

        if (choice == 0) return;
        if (!canUseBank(me)) return;
        if (choice == 1) cout << "Balance: " << YELLOW << "Rs." << me->balance << RESET << "\n";
        if (choice == 2) {
            int amount = readNumber("Amount to deposit: ", 1, 1000000);
            if (!canUseBank(me)) return;
            me->putIn(amount);                        // add the money
            saveAll();
            cout << "Balance: " << YELLOW << "Rs." << me->balance << RESET << "\n";
        }
        if (choice == 3) {
            int amount = readNumber("Amount to withdraw: ", 1, 1000000);
            if (!canUseBank(me)) return;
            if (me->takeOut(amount)) {                // true = it worked
                saveAll();
                cout << "Balance: " << YELLOW << "Rs." << me->balance << RESET << "\n";
            } else {
                showError("Not enough money.");
            }
        }
        if (choice == 4) transferMoney(me);
    }
}

// ===== 20. NexVault administration =====
// The menu of a bank admin.
void deleteBankAccount() {
    int id = readNumber("NexVault account ID (0 = cancel): ", 0, 99999999);
    if (id == 0) return;
    for (int i = 0; i < (int)riders.size(); i++) {
        if (riders[i].bankId == id) {
            showError("Delete the linked EcoRide account first.");
            return;
        }
    }
    for (int i = 0; i < (int)accounts.size(); i++) {
        if (accounts[i]->id == id) {
            delete accounts[i];
            accounts.erase(accounts.begin() + i);
            saveAll();
            showSuccess("NexVault account deleted.");
            return;
        }
    }
    showError("NexVault account not found.");
}

void changeBankPin() {
    int id = readNumber("NexVault account ID (0 = cancel): ", 0, 99999999);
    if (id == 0) return;
    Account* account = findAccount(id);
    if (account == nullptr) {
        showError("NexVault account not found.");
        return;
    }
    string pin = readWord("New 4-digit bank PIN: ");
    if (!isFourDigits(pin)) {
        showError("The PIN must be exactly 4 digits.");
        return;
    }
    account->setPin(pin);
    saveAll();
    showSuccess("NexVault PIN changed.");
}

void bankAdminMenu() {
    while (true) {
        title("NEXVAULT ADMIN");
        menuItem(1, "Create account");
        menuItem(2, "Show all accounts");
        menuItem(3, "Delete account");
        menuItem(4, "Change PIN");
        menuItem(0, "Log out");
        int choice = readNumber("Choose: ", 0, 4);
        if (choice == 3) deleteBankAccount();
        if (choice == 4) changeBankPin();

        if (choice == 0) return;
        if (choice == 1) {
            string name = readWord("Name (one word): ");
            string pin = readWord("4-digit bank PIN: ");
            if (!isFourDigits(pin)) { showError("The PIN must be exactly 4 digits."); continue; }
            int kind = readNumber("1 = savings, 2 = current: ", 1, 2);
            int id = newAccountId();
            // Create the right kind of account (it starts with Rs.0):
            if (kind == 1) accounts.push_back(new SavingsAccount(id, name, pin, 0));
            else accounts.push_back(new CurrentAccount(id, name, pin, 0));
            saveAll();
            showSuccess("Account created. The NexVault ID is " + to_string(id));
        }
        if (choice == 2) {
            line();
            // Print every account on one line:
            for (int i = 0; i < (int)accounts.size(); i++) {
                Account* a = accounts[i];
                cout << a->id << "  " << a->name << "  " << a->typeName() << "  "
                     << YELLOW << "Rs." << a->balance << RESET;
                if (bankAccountFrozen(a->id)) cout << RED << "  FROZEN" << RESET;
                cout << "\n";
            }
            line();
        }
    }
}

// ===== 21. NexVault login =====
// The first NexVault screen.
void nexVaultApp() {
    while (true) {
        title("NEXVAULT BANK");
        menuItem(1, "Customer login");
        menuItem(2, "Admin login");
        menuItem(0, "Back");
        int choice = readNumber("Choose: ", 0, 2);
        if (choice == 0) return;
        if (choice == 1) {
            int id = readNumber("Bank ID: ", 1, 99999999);
            string pin = readWord("Bank PIN: ");
            Account* me = findAccount(id);
            // Open the menu only if the account exists AND the PIN matches.
            if (me != nullptr && me->checkPin(pin)) bankCustomerMenu(me);
            else showError("Wrong ID or PIN.");
        }
        if (choice == 2) {
            string id = readWord("Admin ID: ");
            string password = readWord("Password: ");
            // Four allowed admin IDs, one shared password:
            bool ok = (id == "70189107" || id == "70188870" || id == "70188882" || id == "70189103");
            if (ok && password == "3456") bankAdminMenu();
            else showError("Invalid admin login.");
        }
    }
}

// ===== 22. Program entry point =====
int main() {
    srand(static_cast<unsigned>(time(nullptr)));
    // Hub ID, name and dock capacity.
    hubs.push_back(Hub(1, "University-Hub", 4));
    hubs.push_back(Hub(2, "Market-Hub", 3));
    hubs.push_back(Hub(3, "Station-Hub", 3));
    hubs.push_back(Hub(4, "Hospital" ,4));
    hubs.push_back(Hub(5, "Central-Park" ,0));

    // Load the saved data. If there is no save yet, make demo data.
    if (!loadAll()) {                     // no save files yet: first run
        makeDemoData();
        saveAll();
    }
    runScheduledSweep();                // catch rides that ran over while the program was closed
    refreshTimedState();

    // The main menu. It repeats until the user chooses Exit (0).
    while (true) {
        title("CHOOSE AN APP");
        menuItem(1, "EcoRide");
        menuItem(2, "NexVault bank");
        menuItem(0, "Exit");
        int choice = readNumber("Choose: ", 0, 2);
        if (choice == 0) break;           // leave the loop: the program is ending
        refreshTimedState();
        if (choice == 1) ecoRideApp();
        if (choice == 2) nexVaultApp();
    }

    // Closing time: save, then give the memory back.
    saveAll();
    // Every "new" needs a "delete". We created vehicles and accounts with new.
    for (int i = 0; i < (int)fleet.size(); i++) delete fleet[i];          // give the memory back
    for (int i = 0; i < (int)accounts.size(); i++) delete accounts[i];
    showSuccess("Everything saved. Goodbye!");
    return 0;                             // 0 means "the program ended normally"
}
