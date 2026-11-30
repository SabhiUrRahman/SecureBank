#include "bank.h"
#include "utils.h"

using namespace std;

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

int findTransaction(const vector<Transaction>& transactions, int id) {
    for (size_t i = 0; i < transactions.size(); i++) {
        if (transactions[i].id == id) {
            return (int)i;
        }
    }
    return -1;
}

int nextAccountNumber(const vector<Account>& accounts) {
    int highest = 100000;
    for (size_t i = 0; i < accounts.size(); i++) {
        if (accounts[i].accountNumber > highest) {
            highest = accounts[i].accountNumber;
        }
    }
    return highest + 1;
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
    if (amount > account.balance) {
        return "Not enough balance. You have " + formatMoney(account.balance) + ".";
    }
    return "";
}

string checkDeposit(const vector<Account>& accounts, int accountIndex, Paisa amount) {
    string problem = checkAccountCanUseMoney(accounts, accountIndex);
    if (problem == "") problem = checkAmount(amount, MAX_DEPOSIT, "deposit");
    if (problem == "" && accounts[accountIndex].balance + amount > MAX_BALANCE) {
        problem = "This deposit would go over the account limit.";
    }
    return problem;
}

string checkWithdraw(const vector<Account>& accounts, int accountIndex, Paisa amount) {
    string problem = checkAccountCanUseMoney(accounts, accountIndex);
    if (problem == "") problem = checkAmount(amount, MAX_WITHDRAW, "withdrawal");
    if (problem == "") problem = checkEnoughBalance(accounts[accountIndex], amount);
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

string checkTransfer(const vector<Account>& accounts, int fromIndex, int toAccountNumber, Paisa amount) {
    string problem = checkAccountCanUseMoney(accounts, fromIndex);
    if (problem == "") problem = checkReceiver(accounts, fromIndex, toAccountNumber);
    if (problem == "") problem = checkAmount(amount, MAX_TRANSFER, "transfer");
    if (problem == "") problem = checkEnoughBalance(accounts[fromIndex], amount);
    if (problem == "") {
        int toIndex = findAccountByNumber(accounts, toAccountNumber);
        if (accounts[toIndex].balance + amount > MAX_BALANCE) {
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
    string problem = checkWithdraw(accounts, accountIndex, amount);
    if (problem != "") return problem;

    Account& account = accounts[accountIndex];
    account.balance -= amount;
    made = recordTransaction(transactions, account.accountNumber, "WITHDRAW", amount, account.balance, 0);
    return "";
}

string transfer(vector<Account>& accounts, vector<Transaction>& transactions,
                int fromIndex, int toAccountNumber, Paisa amount, Transaction& made) {
    string problem = checkTransfer(accounts, fromIndex, toAccountNumber, amount);
    if (problem != "") return problem;

    // All checks passed: change both balances together.
    Account& sender = accounts[fromIndex];
    Account& receiver = accounts[findAccountByNumber(accounts, toAccountNumber)];
    sender.balance -= amount;
    receiver.balance += amount;

    made = recordTransaction(transactions, sender.accountNumber, "TRANSFER_OUT",
                             amount, sender.balance, receiver.accountNumber);
    recordTransaction(transactions, receiver.accountNumber, "TRANSFER_IN",
                      amount, receiver.balance, sender.accountNumber);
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
