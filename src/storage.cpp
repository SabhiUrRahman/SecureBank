#include "storage.h"
#include "bank.h"
#include "utils.h"

#include <fstream>
#include <cstdio>
#include <cstdlib>

using namespace std;

static bool canWriteIn(const string& folder) {
    string testFile = folder + "write_test.tmp";
    ofstream file(testFile);
    if (!file.is_open()) {
        return false;
    }
    file.close();
    remove(testFile.c_str());
    return true;
}

bool foldersAreWritable() {
    return canWriteIn("data/") && canWriteIn(RECEIPTS_FOLDER);
}

// Converts text to a number only when every character is a digit.
static bool toNumber(const string& text, long long& value) {
    string clean = text;
    bool negative = false;
    if (!clean.empty() && clean[0] == '-') {
        negative = true;
        clean = clean.substr(1);
    }
    if (!isDigitsOnly(clean) || clean.size() > 15) {
        return false;
    }
    value = stoll(clean);
    if (negative) {
        value = -value;
    }
    return true;
}

int loadAccounts(vector<Account>& accounts) {
    accounts.clear();
    ifstream file(ACCOUNTS_FILE);
    if (!file.is_open()) {
        return 0;                         // first run: no file yet
    }

    int damaged = 0;
    string line;
    while (getline(file, line)) {
        line = trim(line);
        if (line.empty()) {
            continue;
        }
        // 26 fields since phase 5 (22 in phase 4, 19 in phase 3, 18 in phase 2, 10 in phase 1).
        // Older lines still load, with the newer details left empty or at their defaults.
        vector<string> f = splitLine(line, '|');
        bool oldFormat = (f.size() == 10);
        long long number = 0, failed = 0, locked = 0, balance = 0, failedPins = 0, verified = 1;
        long long dailyLimit = 0, pendingLimit = 0, pendingLimitAt = 0;
        long long coolingUntil = 0, passwordChangedAt = 0, heldAmount = 0;
        if (f.size() >= 22 && (!toNumber(f[19], dailyLimit) || !toNumber(f[20], pendingLimit) ||
                               !toNumber(f[21], pendingLimitAt))) {
            damaged++;
            continue;
        }
        if (f.size() == 26 && (!toNumber(f[23], coolingUntil) || !toNumber(f[24], passwordChangedAt) ||
                               !toNumber(f[25], heldAmount))) {
            damaged++;
            continue;
        }
        if ((f.size() != 10 && f.size() != 18 && f.size() != 19 && f.size() != 22 && f.size() != 26) ||
            !toNumber(f[0], number) || !toNumber(f[6], failed) ||
            !toNumber(f[7], locked) || !toNumber(f[8], balance)) {
            damaged++;
            continue;
        }
        if (!oldFormat && (!toNumber(f[16], failedPins) || !toNumber(f[17], verified))) {
            damaged++;
            continue;
        }
        Account a;
        a.accountNumber = (int)number;
        a.username = f[1];
        a.fullName = f[2];
        a.salt = f[3];
        a.passwordHash = f[4];
        a.role = (f[5] == "admin") ? "officer" : f[5];   // before phase 5 the officer was called "admin"
        a.failedLogins = (int)failed;
        a.locked = (locked == 1);
        a.balance = balance;
        a.createdAt = f[9];
        a.cnic = oldFormat ? "" : f[10];
        a.dateOfBirth = oldFormat ? "" : f[11];
        a.mobile = oldFormat ? "" : f[12];
        a.accountType = oldFormat ? (a.role == "customer" ? "current" : "") : f[13];
        a.pinSalt = oldFormat ? "" : f[14];
        a.pinHash = oldFormat ? "" : f[15];    // empty: the customer sets a PIN on first use
        a.failedPins = (int)failedPins;
        a.verified = (verified == 1);
        a.lastLogin = (f.size() >= 19) ? f[18] : "";
        if (f.size() >= 22) {
            a.dailyLimit = dailyLimit;
            a.pendingLimit = pendingLimit;
            a.pendingLimitAt = pendingLimitAt;
        } else {
            a.dailyLimit = (a.role == "customer") ? limitsFor(a.accountType).defaultDaily : 0;
            a.pendingLimit = 0;
            a.pendingLimitAt = 0;
        }
        a.deviceId = (f.size() == 26) ? f[22] : "";
        a.coolingUntil = coolingUntil;
        a.passwordChangedAt = passwordChangedAt;
        a.heldAmount = heldAmount;
        accounts.push_back(a);
    }
    return damaged;
}

int loadTransactions(vector<Transaction>& transactions) {
    transactions.clear();
    ifstream file(TRANSACTIONS_FILE);
    if (!file.is_open()) {
        return 0;
    }

    int damaged = 0;
    string line;
    while (getline(file, line)) {
        line = trim(line);
        if (line.empty()) {
            continue;
        }
        vector<string> f = splitLine(line, '|');
        long long id = 0, account = 0, amount = 0, after = 0, other = 0;
        if (f.size() != 7 || !toNumber(f[0], id) || !toNumber(f[1], account) ||
            !toNumber(f[3], amount) || !toNumber(f[4], after) || !toNumber(f[5], other)) {
            damaged++;
            continue;
        }
        Transaction t;
        t.id = (int)id;
        t.accountNumber = (int)account;
        t.type = f[2];
        t.amount = amount;
        t.balanceAfter = after;
        t.otherAccount = (int)other;
        t.dateTime = f[6];
        transactions.push_back(t);
    }
    return damaged;
}

bool saveAccounts(const vector<Account>& accounts) {
    ofstream file(ACCOUNTS_FILE);
    if (!file.is_open()) {
        return false;
    }
    for (size_t i = 0; i < accounts.size(); i++) {
        const Account& a = accounts[i];
        file << a.accountNumber << '|' << a.username << '|' << a.fullName << '|'
             << a.salt << '|' << a.passwordHash << '|' << a.role << '|'
             << a.failedLogins << '|' << (a.locked ? 1 : 0) << '|'
             << a.balance << '|' << a.createdAt << '|'
             << a.cnic << '|' << a.dateOfBirth << '|' << a.mobile << '|'
             << a.accountType << '|' << a.pinSalt << '|' << a.pinHash << '|'
             << a.failedPins << '|' << (a.verified ? 1 : 0) << '|' << a.lastLogin << '|'
             << a.dailyLimit << '|' << a.pendingLimit << '|' << a.pendingLimitAt << '|'
             << a.deviceId << '|' << a.coolingUntil << '|' << a.passwordChangedAt << '|' << a.heldAmount << '\n';
    }
    return file.good();
}

bool saveTransactions(const vector<Transaction>& transactions) {
    ofstream file(TRANSACTIONS_FILE);
    if (!file.is_open()) {
        return false;
    }
    for (size_t i = 0; i < transactions.size(); i++) {
        const Transaction& t = transactions[i];
        file << t.id << '|' << t.accountNumber << '|' << t.type << '|'
             << t.amount << '|' << t.balanceAfter << '|' << t.otherAccount << '|'
             << t.dateTime << '\n';
    }
    return file.good();
}

int loadPayees(vector<Beneficiary>& payees) {
    payees.clear();
    ifstream file(PAYEES_FILE);
    if (!file.is_open()) {
        return 0;
    }
    int damaged = 0;
    string line;
    while (getline(file, line)) {
        line = trim(line);
        if (line.empty()) {
            continue;
        }
        vector<string> f = splitLine(line, '|');
        long long owner = 0, payee = 0, addedAtSeconds = 0;     // 5 fields since phase 5, 4 before
        if ((f.size() != 4 && f.size() != 5) || !toNumber(f[0], owner) || !toNumber(f[1], payee) ||
            (f.size() == 5 && !toNumber(f[4], addedAtSeconds))) {
            damaged++;
            continue;
        }
        Beneficiary b;
        b.ownerAccount = (int)owner;
        b.payeeAccount = (int)payee;
        b.nickname = f[2];
        b.addedAt = f[3];
        b.addedAtSeconds = addedAtSeconds;
        payees.push_back(b);
    }
    return damaged;
}

bool savePayees(const vector<Beneficiary>& payees) {
    ofstream file(PAYEES_FILE);
    if (!file.is_open()) {
        return false;
    }
    for (size_t i = 0; i < payees.size(); i++) {
        const Beneficiary& b = payees[i];
        file << b.ownerAccount << '|' << b.payeeAccount << '|' << b.nickname << '|' << b.addedAt << '|'
             << b.addedAtSeconds << '\n';
    }
    return file.good();
}

int loadAlerts(vector<Alert>& alerts) {
    alerts.clear();
    ifstream file(ALERTS_FILE);
    if (!file.is_open()) {
        return 0;
    }
    int damaged = 0;
    string line;
    while (getline(file, line)) {
        line = trim(line);
        if (line.empty()) {
            continue;
        }
        vector<string> f = splitLine(line, '|');
        long long account = 0, read = 0;
        if (f.size() != 4 || !toNumber(f[0], account) || !toNumber(f[3], read)) {
            damaged++;
            continue;
        }
        Alert a;
        a.accountNumber = (int)account;
        a.dateTime = f[1];
        a.message = f[2];
        a.read = (read == 1);
        alerts.push_back(a);
    }
    return damaged;
}

bool saveAlerts(const vector<Alert>& alerts) {
    ofstream file(ALERTS_FILE);
    if (!file.is_open()) {
        return false;
    }
    for (size_t i = 0; i < alerts.size(); i++) {
        const Alert& a = alerts[i];
        file << a.accountNumber << '|' << a.dateTime << '|' << a.message << '|' << (a.read ? 1 : 0) << '\n';
    }
    return file.good();
}

// Reads all lines of a data file, split into fields. Returns false if the file is missing.
static bool readRecords(const string& fileName, vector< vector<string> >& records) {
    records.clear();
    ifstream file(fileName);
    if (!file.is_open()) {
        return false;
    }
    string line;
    while (getline(file, line)) {
        line = trim(line);
        if (!line.empty()) {
            records.push_back(splitLine(line, '|'));
        }
    }
    return true;
}

int loadHeld(vector<HeldTransfer>& held) {
    held.clear();
    vector< vector<string> > records;
    readRecords(HELD_FILE, records);
    int damaged = 0;
    for (size_t i = 0; i < records.size(); i++) {
        const vector<string>& f = records[i];
        long long id = 0, from = 0, to = 0, amount = 0;
        if (f.size() != 9 || !toNumber(f[0], id) || !toNumber(f[1], from) || !toNumber(f[2], to) ||
            !toNumber(f[3], amount)) {
            damaged++;
            continue;
        }
        HeldTransfer h;
        h.id = (int)id;
        h.fromAccount = (int)from;
        h.toAccount = (int)to;
        h.amount = amount;
        h.reason = f[4];
        h.requestedAt = f[5];
        h.status = f[6];
        h.officer = f[7];
        h.manager = f[8];
        held.push_back(h);
    }
    return damaged;
}

bool saveHeld(const vector<HeldTransfer>& held) {
    ofstream file(HELD_FILE);
    if (!file.is_open()) {
        return false;
    }
    for (size_t i = 0; i < held.size(); i++) {
        const HeldTransfer& h = held[i];
        file << h.id << '|' << h.fromAccount << '|' << h.toAccount << '|' << h.amount << '|' << h.reason << '|'
             << h.requestedAt << '|' << h.status << '|' << h.officer << '|' << h.manager << '\n';
    }
    return file.good();
}

int loadApprovals(vector<Approval>& approvals) {
    approvals.clear();
    vector< vector<string> > records;
    readRecords(APPROVALS_FILE, records);
    int damaged = 0;
    for (size_t i = 0; i < records.size(); i++) {
        const vector<string>& f = records[i];
        long long id = 0, target = 0;
        if (f.size() != 8 || !toNumber(f[0], id) || !toNumber(f[2], target)) {
            damaged++;
            continue;
        }
        Approval a;
        a.id = (int)id;
        a.kind = f[1];
        a.target = (int)target;
        a.note = f[3];
        a.maker = f[4];
        a.checker = f[5];
        a.status = f[6];
        a.createdAt = f[7];
        approvals.push_back(a);
    }
    return damaged;
}

bool saveApprovals(const vector<Approval>& approvals) {
    ofstream file(APPROVALS_FILE);
    if (!file.is_open()) {
        return false;
    }
    for (size_t i = 0; i < approvals.size(); i++) {
        const Approval& a = approvals[i];
        file << a.id << '|' << a.kind << '|' << a.target << '|' << a.note << '|' << a.maker << '|'
             << a.checker << '|' << a.status << '|' << a.createdAt << '\n';
    }
    return file.good();
}

int loadComplaints(vector<Complaint>& complaints) {
    complaints.clear();
    vector< vector<string> > records;
    readRecords(COMPLAINTS_FILE, records);
    int damaged = 0;
    for (size_t i = 0; i < records.size(); i++) {
        const vector<string>& f = records[i];
        long long id = 0, account = 0;
        if (f.size() != 8 || !toNumber(f[0], id) || !toNumber(f[1], account)) {
            damaged++;
            continue;
        }
        Complaint c;
        c.id = (int)id;
        c.accountNumber = (int)account;
        c.category = f[2];
        c.text = f[3];
        c.status = f[4];
        c.reply = f[5];
        c.createdAt = f[6];
        c.closedBy = f[7];
        complaints.push_back(c);
    }
    return damaged;
}

bool saveComplaints(const vector<Complaint>& complaints) {
    ofstream file(COMPLAINTS_FILE);
    if (!file.is_open()) {
        return false;
    }
    for (size_t i = 0; i < complaints.size(); i++) {
        const Complaint& c = complaints[i];
        file << c.id << '|' << c.accountNumber << '|' << c.category << '|' << c.text << '|' << c.status << '|'
             << c.reply << '|' << c.createdAt << '|' << c.closedBy << '\n';
    }
    return file.good();
}

// This computer's device ID, made once and kept in a file, like a phone's app install ID.
string loadOrCreateDeviceId() {
    ifstream in(DEVICE_FILE);
    string id;
    if (in.is_open() && getline(in, id)) {
        id = trim(id);
        if (id.size() >= 6 && isSafeText(id, 30)) {
            return id;
        }
    }
    id = newDeviceId();
    ofstream out(DEVICE_FILE);
    out << id << '\n';
    return id;
}

string newDeviceId() {
    const char digits[] = "0123456789ABCDEF";
    string id = "DEV-";
    for (int i = 0; i < 6; i++) {
        id += digits[rand() % 16];
    }
    return id;
}

int loadBank(BankData& bank) {
    return loadAccounts(bank.accounts) + loadTransactions(bank.transactions) +
           loadPayees(bank.payees) + loadAlerts(bank.alerts) + loadHeld(bank.held) +
           loadApprovals(bank.approvals) + loadComplaints(bank.complaints);
}

bool saveBank(const BankData& bank) {
    bool accountsSaved = saveAccounts(bank.accounts);
    bool transactionsSaved = saveTransactions(bank.transactions);
    bool payeesSaved = savePayees(bank.payees);
    bool alertsSaved = saveAlerts(bank.alerts);
    bool heldSaved = saveHeld(bank.held);
    bool approvalsSaved = saveApprovals(bank.approvals);
    bool complaintsSaved = saveComplaints(bank.complaints);
    return accountsSaved && transactionsSaved && payeesSaved && alertsSaved &&
           heldSaved && approvalsSaved && complaintsSaved;
}

void logActivity(const string& event, const string& username) {
    ofstream file(ACTIVITY_FILE, ios::app);   // ios::app = add to the end
    if (file.is_open()) {
        file << currentDateTime() << " | " << event << " | " << username << '\n';
    }
}

vector<string> lastActivityLines(int count) {
    vector<string> all;
    ifstream file(ACTIVITY_FILE);
    string line;
    while (getline(file, line)) {
        all.push_back(line);
    }
    vector<string> last;
    int start = (int)all.size() - count;
    if (start < 0) {
        start = 0;
    }
    for (int i = start; i < (int)all.size(); i++) {
        last.push_back(all[i]);
    }
    return last;
}
