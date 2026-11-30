#include "storage.h"
#include "bank.h"
#include "utils.h"

#include <fstream>
#include <cstdio>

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
        // 22 fields since phase 4 (19 in phase 3, 18 in phase 2, 10 in phase 1).
        // Older lines still load, with the newer details left empty or at their defaults.
        vector<string> f = splitLine(line, '|');
        bool oldFormat = (f.size() == 10);
        long long number = 0, failed = 0, locked = 0, balance = 0, failedPins = 0, verified = 1;
        long long dailyLimit = 0, pendingLimit = 0, pendingLimitAt = 0;
        if (f.size() == 22 && (!toNumber(f[19], dailyLimit) || !toNumber(f[20], pendingLimit) ||
                               !toNumber(f[21], pendingLimitAt))) {
            damaged++;
            continue;
        }
        if ((f.size() != 10 && f.size() != 18 && f.size() != 19 && f.size() != 22) ||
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
        a.role = f[5];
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
        if (f.size() == 22) {
            a.dailyLimit = dailyLimit;
            a.pendingLimit = pendingLimit;
            a.pendingLimitAt = pendingLimitAt;
        } else {
            a.dailyLimit = (a.role == "customer") ? limitsFor(a.accountType).defaultDaily : 0;
            a.pendingLimit = 0;
            a.pendingLimitAt = 0;
        }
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
             << a.dailyLimit << '|' << a.pendingLimit << '|' << a.pendingLimitAt << '\n';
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
        long long owner = 0, payee = 0;
        if (f.size() != 4 || !toNumber(f[0], owner) || !toNumber(f[1], payee)) {
            damaged++;
            continue;
        }
        Beneficiary b;
        b.ownerAccount = (int)owner;
        b.payeeAccount = (int)payee;
        b.nickname = f[2];
        b.addedAt = f[3];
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
        file << b.ownerAccount << '|' << b.payeeAccount << '|' << b.nickname << '|' << b.addedAt << '\n';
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

int loadBank(BankData& bank) {
    return loadAccounts(bank.accounts) + loadTransactions(bank.transactions) +
           loadPayees(bank.payees) + loadAlerts(bank.alerts);
}

bool saveBank(const BankData& bank) {
    bool accountsSaved = saveAccounts(bank.accounts);
    bool transactionsSaved = saveTransactions(bank.transactions);
    bool payeesSaved = savePayees(bank.payees);
    bool alertsSaved = saveAlerts(bank.alerts);
    return accountsSaved && transactionsSaved && payeesSaved && alertsSaved;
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
