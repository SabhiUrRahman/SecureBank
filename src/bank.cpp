#include "bank.h"
#include "utils.h"

#include <ctime>

using namespace std;

// ---------- limits ----------

// An Asaan account is the simple everyday account, so it gets lower limits.
Limits limitsFor(const string& accountType) {
    Limits limits;
    if (accountType == "asaan") {
        limits.maxDeposit = 10000000LL;        // Rs 100,000
        limits.maxWithdraw = 2500000LL;        // Rs 25,000
        limits.maxTransfer = 5000000LL;        // Rs 50,000
        limits.maxBalance = 100000000LL;       // Rs 1,000,000
        limits.defaultDaily = 5000000LL;       // Rs 50,000 a day
        limits.maxDaily = 10000000LL;          // Rs 100,000 a day
    } else {
        limits.maxDeposit = 50000000LL;        // Rs 500,000
        limits.maxWithdraw = 5000000LL;        // Rs 50,000
        limits.maxTransfer = 10000000LL;       // Rs 100,000
        limits.maxBalance = 100000000000LL;    // Rs 1,000,000,000
        limits.defaultDaily = 20000000LL;      // Rs 200,000 a day
        limits.maxDaily = 50000000LL;          // Rs 500,000 a day
    }
    return limits;
}

// ---------- daily limit ----------

// Money that left the account on one day: withdrawals and transfers sent.
// Transaction times start with the date, like "2026-11-30 14:05:09".
Paisa spentOn(const vector<Transaction>& transactions, int accountNumber, const string& day) {
    Paisa total = 0;
    for (size_t i = 0; i < transactions.size(); i++) {
        const Transaction& t = transactions[i];
        bool moneyOut = (t.type == "WITHDRAW" || t.type == "TRANSFER_OUT");
        if (moneyOut && t.accountNumber == accountNumber && t.dateTime.substr(0, 10) == day) {
            total += t.amount;
        }
    }
    return total;
}

// Money on hold for a staff check counts too, so holds cannot be used to get round the limit.
Paisa dailyLeft(const vector<Account>& accounts, const vector<Transaction>& transactions, int accountIndex) {
    const Account& a = accounts[accountIndex];
    Paisa left = a.dailyLimit - spentOn(transactions, a.accountNumber, currentDateTime().substr(0, 10)) -
                 a.heldAmount;
    return left < 0 ? 0 : left;
}

Paisa availableBalance(const Account& account) {
    return account.balance - account.heldAmount;
}

string changeDailyLimit(Account& account, Paisa newLimit, long long now, bool& raisedLater) {
    Limits limits = limitsFor(account.accountType);
    raisedLater = false;
    if (newLimit <= 0) {
        return "The daily limit must be more than zero.";
    }
    if (newLimit > limits.maxDaily) {
        return "The highest daily limit for this account is " + formatMoney(limits.maxDaily) + ".";
    }
    if (newLimit == account.dailyLimit) {
        return "Your daily limit is already " + formatMoney(newLimit) + ".";
    }
    if (newLimit < account.dailyLimit) {
        account.dailyLimit = newLimit;      // lowering is safe, so it works at once
        account.pendingLimit = 0;           // and it cancels any raise that was waiting
        account.pendingLimitAt = 0;
        return "";
    }
    account.pendingLimit = newLimit;        // raising waits, in case someone else is in the account
    account.pendingLimitAt = now + LIMIT_RAISE_WAIT_SECONDS;
    raisedLater = true;
    return "";
}

bool applyPendingLimit(Account& account, long long now) {
    if (account.pendingLimit > 0 && now >= account.pendingLimitAt) {
        account.dailyLimit = account.pendingLimit;
        account.pendingLimit = 0;
        account.pendingLimitAt = 0;
        return true;
    }
    return false;
}

static string checkDailyLimit(const vector<Account>& accounts, const vector<Transaction>& transactions,
                              int accountIndex, Paisa amount) {
    Paisa left = dailyLeft(accounts, transactions, accountIndex);
    if (amount > left) {
        return "This would go over your daily limit of " + formatMoney(accounts[accountIndex].dailyLimit) +
               ". You can still take out " + formatMoney(left) + " today.";
    }
    return "";
}

// ---------- finding things ----------

int findAccountByNumber(const vector<Account>& accounts, int accountNumber) {
    for (size_t i = 0; i < accounts.size(); i++) {
        if (accounts[i].accountNumber == accountNumber) {
            return (int)i;
        }
    }
    return -1;
}

// Usernames are compared without caring about capital letters,
// so "Ali" and "ali" cannot be two different people.
int findAccountByUsername(const vector<Account>& accounts, const string& username) {
    string wanted = toLowerCase(username);
    for (size_t i = 0; i < accounts.size(); i++) {
        if (toLowerCase(accounts[i].username) == wanted) {
            return (int)i;
        }
    }
    return -1;
}

int findAccountByCnic(const vector<Account>& accounts, const string& cnic) {
    for (size_t i = 0; i < accounts.size(); i++) {
        if (accounts[i].cnic != "" && accounts[i].cnic == cnic) {
            return (int)i;
        }
    }
    return -1;
}

int findTransaction(const vector<Transaction>& transactions, int id) {
    for (size_t i = 0; i < transactions.size(); i++) {
        if (transactions[i].id == id) {
            return (int)i;
        }
    }
    return -1;
}

// Customers get account numbers from 100001; staff get staff numbers from 900001,
// like real banks keep employee IDs apart from customer accounts.
int nextAccountNumber(const vector<Account>& accounts, const string& role) {
    bool staff = (role != "customer");
    int highest = staff ? 900000 : 100000;
    for (size_t i = 0; i < accounts.size(); i++) {
        bool otherIsStaff = (accounts[i].role != "customer");
        if (otherIsStaff == staff && accounts[i].accountNumber > highest) {
            highest = accounts[i].accountNumber;
        }
    }
    int number = highest + 1;
    while (findAccountByNumber(accounts, number) != -1) {
        number++;                // never reuse a number, even from older data files
    }
    return number;
}

int nextTransactionId(const vector<Transaction>& transactions) {
    int highest = 0;
    for (size_t i = 0; i < transactions.size(); i++) {
        if (transactions[i].id > highest) {
            highest = transactions[i].id;
        }
    }
    return highest + 1;
}

bool hasCustomers(const vector<Account>& accounts) {
    for (size_t i = 0; i < accounts.size(); i++) {
        if (accounts[i].role == "customer") {
            return true;
        }
    }
    return false;
}

// ---------- checks ----------

// Shared by every money action: does this account exist, and may it use money?
static string checkAccountCanUseMoney(const vector<Account>& accounts, int index) {
    if (index < 0 || index >= (int)accounts.size()) {
        return "Account not found.";
    }
    if (accounts[index].role != "customer") {
        return "Only customer accounts can hold money.";
    }
    if (accounts[index].locked) {
        return "This account is locked.";
    }
    return "";
}

// Shared by every money action: is the amount above zero and inside the limit?
// 'action' is the word used in the message: "deposit", "withdrawal" or "transfer".
static string checkAmount(Paisa amount, Paisa limit, const string& action) {
    if (amount <= 0) {
        return "Amount must be more than zero.";
    }
    if (amount > limit) {
        return "One " + action + " can be at most " + formatMoney(limit) + ".";
    }
    return "";
}

static string checkEnoughBalance(const Account& account, Paisa amount) {
    if (amount > availableBalance(account)) {
        if (account.heldAmount > 0) {
            return "Not enough balance. You have " + formatMoney(availableBalance(account)) +
                   " available (" + formatMoney(account.heldAmount) + " is on hold for a security check).";
        }
        return "Not enough balance. You have " + formatMoney(account.balance) + ".";
    }
    return "";
}

// Money can come in at once, but it can only go out after the identity check
// (like an Asaan account before its NADRA verification), and not during the
// 2-hour cooling-off after a new device.
static string checkMoneyOutAllowed(const Account& account) {
    if (!account.verified) {
        return "Withdrawals and transfers open after a bank officer verifies your CNIC.";
    }
    if ((long long)time(0) < account.coolingUntil) {
        return "A new device was added to this account, so for your safety no money can leave it until " +
               formatTime(account.coolingUntil) + ".";
    }
    return "";
}

string checkDeposit(const vector<Account>& accounts, int accountIndex, Paisa amount) {
    string problem = checkAccountCanUseMoney(accounts, accountIndex);
    if (problem != "") return problem;
    Limits limits = limitsFor(accounts[accountIndex].accountType);
    problem = checkAmount(amount, limits.maxDeposit, "deposit");
    if (problem == "" && accounts[accountIndex].balance + amount > limits.maxBalance) {
        problem = "This deposit would take the balance over the account limit of " +
                  formatMoney(limits.maxBalance) + ".";
    }
    return problem;
}

string checkWithdraw(const vector<Account>& accounts, const vector<Transaction>& transactions,
                     int accountIndex, Paisa amount) {
    string problem = checkAccountCanUseMoney(accounts, accountIndex);
    if (problem != "") return problem;
    problem = checkMoneyOutAllowed(accounts[accountIndex]);
    if (problem == "") {
        problem = checkAmount(amount, limitsFor(accounts[accountIndex].accountType).maxWithdraw, "withdrawal");
    }
    if (problem == "") problem = checkEnoughBalance(accounts[accountIndex], amount);
    if (problem == "") problem = checkDailyLimit(accounts, transactions, accountIndex, amount);
    return problem;
}

string checkReceiver(const vector<Account>& accounts, int fromIndex, int toAccountNumber) {
    int toIndex = findAccountByNumber(accounts, toAccountNumber);
    if (toIndex == -1 || accounts[toIndex].role != "customer") {
        return "Receiver account not found. Check the number and try again.";
    }
    if (toIndex == fromIndex) {
        return "You cannot transfer to your own account.";
    }
    if (accounts[toIndex].locked) {
        return "The receiver account cannot accept money right now.";
    }
    return "";
}

string checkTransfer(const vector<Account>& accounts, const vector<Transaction>& transactions,
                     int fromIndex, int toAccountNumber, Paisa amount) {
    string problem = checkAccountCanUseMoney(accounts, fromIndex);
    if (problem != "") return problem;
    problem = checkMoneyOutAllowed(accounts[fromIndex]);
    if (problem == "") problem = checkReceiver(accounts, fromIndex, toAccountNumber);
    if (problem == "") {
        problem = checkAmount(amount, limitsFor(accounts[fromIndex].accountType).maxTransfer, "transfer");
    }
    if (problem == "") problem = checkEnoughBalance(accounts[fromIndex], amount);
    if (problem == "") problem = checkDailyLimit(accounts, transactions, fromIndex, amount);
    if (problem == "") {
        int toIndex = findAccountByNumber(accounts, toAccountNumber);
        if (accounts[toIndex].balance + amount > limitsFor(accounts[toIndex].accountType).maxBalance) {
            problem = "The receiver account cannot accept this amount.";
        }
    }
    return problem;
}

// ---------- money actions ----------

// Adds one line to the bank's records and returns it.
static Transaction recordTransaction(vector<Transaction>& transactions, int accountNumber,
                                     const string& type, Paisa amount, Paisa balanceAfter,
                                     int otherAccount) {
    Transaction t;
    t.id = nextTransactionId(transactions);
    t.accountNumber = accountNumber;
    t.type = type;
    t.amount = amount;
    t.balanceAfter = balanceAfter;
    t.otherAccount = otherAccount;
    t.dateTime = currentDateTime();
    transactions.push_back(t);
    return t;
}

string deposit(vector<Account>& accounts, vector<Transaction>& transactions,
               int accountIndex, Paisa amount, Transaction& made) {
    string problem = checkDeposit(accounts, accountIndex, amount);
    if (problem != "") return problem;

    Account& account = accounts[accountIndex];
    account.balance += amount;
    made = recordTransaction(transactions, account.accountNumber, "DEPOSIT", amount, account.balance, 0);
    return "";
}

string withdraw(vector<Account>& accounts, vector<Transaction>& transactions,
                int accountIndex, Paisa amount, Transaction& made) {
    string problem = checkWithdraw(accounts, transactions, accountIndex, amount);
    if (problem != "") return problem;

    Account& account = accounts[accountIndex];
    account.balance -= amount;
    made = recordTransaction(transactions, account.accountNumber, "WITHDRAW", amount, account.balance, 0);
    return "";
}

// Changes both balances together and records both sides. Callers check first.
static void moveMoney(vector<Account>& accounts, vector<Transaction>& transactions,
                      int fromIndex, int toAccountNumber, Paisa amount, Transaction& made) {
    Account& sender = accounts[fromIndex];
    Account& receiver = accounts[findAccountByNumber(accounts, toAccountNumber)];
    sender.balance -= amount;
    receiver.balance += amount;

    made = recordTransaction(transactions, sender.accountNumber, "TRANSFER_OUT",
                             amount, sender.balance, receiver.accountNumber);
    recordTransaction(transactions, receiver.accountNumber, "TRANSFER_IN",
                      amount, receiver.balance, sender.accountNumber);
}

string transfer(vector<Account>& accounts, vector<Transaction>& transactions,
                int fromIndex, int toAccountNumber, Paisa amount, Transaction& made) {
    string problem = checkTransfer(accounts, transactions, fromIndex, toAccountNumber, amount);
    if (problem != "") return problem;
    moveMoney(accounts, transactions, fromIndex, toAccountNumber, amount, made);
    return "";
}

// A held transfer that two staff members approved. Its money was already set
// aside (heldAmount) and its limits were checked when the customer asked, so here
// only the accounts themselves are checked again.
string transferApproved(vector<Account>& accounts, vector<Transaction>& transactions,
                        int fromIndex, int toAccountNumber, Paisa amount, Transaction& made) {
    string problem = checkAccountCanUseMoney(accounts, fromIndex);
    if (problem == "") problem = checkReceiver(accounts, fromIndex, toAccountNumber);
    if (problem == "" && amount > accounts[fromIndex].balance) {
        problem = "The sender's balance is too low now.";
    }
    if (problem == "") {
        int toIndex = findAccountByNumber(accounts, toAccountNumber);
        if (accounts[toIndex].balance + amount > limitsFor(accounts[toIndex].accountType).maxBalance) {
            problem = "The receiver account cannot accept this amount.";
        }
    }
    if (problem != "") return problem;
    moveMoney(accounts, transactions, fromIndex, toAccountNumber, amount, made);
    return "";
}

// ---------- reports ----------

vector<Transaction> lastTransactions(const vector<Transaction>& transactions,
                                     int accountNumber, int count) {
    vector<Transaction> mine;
    for (size_t i = 0; i < transactions.size(); i++) {
        if (transactions[i].accountNumber == accountNumber) {
            mine.push_back(transactions[i]);
        }
    }
    vector<Transaction> last;
    int start = (int)mine.size() - count;
    if (start < 0) {
        start = 0;
    }
    for (int i = start; i < (int)mine.size(); i++) {
        last.push_back(mine[i]);
    }
    return last;
}

Paisa bankTotal(const vector<Account>& accounts) {
    Paisa total = 0;
    for (size_t i = 0; i < accounts.size(); i++) {
        total += accounts[i].balance;
    }
    return total;
}

string typeLabel(const string& type) {
    if (type == "DEPOSIT") return "Deposit";
    if (type == "WITHDRAW") return "Withdrawal";
    if (type == "TRANSFER_OUT") return "Transfer sent";
    if (type == "TRANSFER_IN") return "Transfer received";
    return type;
}
