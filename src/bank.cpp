#include "bank.h"
#include "utils.h"

using namespace std;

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

int findTransaction(const vector<Transaction>& transactions, int id) {
    for (size_t i = 0; i < transactions.size(); i++) {
        if (transactions[i].id == id) {
            return (int)i;
        }
    }
    return -1;
}

static Transaction makeTransaction(int id, int accountNumber, const string& type,
                                   Paisa amount, Paisa balanceAfter, int otherAccount) {
    Transaction t;
    t.id = id;
    t.accountNumber = accountNumber;
    t.type = type;
    t.amount = amount;
    t.balanceAfter = balanceAfter;
    t.otherAccount = otherAccount;
    t.dateTime = currentDateTime();
    return t;
}

// Checks shared by every money operation.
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

string deposit(vector<Account>& accounts, vector<Transaction>& transactions,
               int accountIndex, Paisa amount, Transaction& made) {
    string problem = checkAccountCanUseMoney(accounts, accountIndex);
    if (problem != "") return problem;
    if (amount <= 0) return "Amount must be more than zero.";
    if (amount > MAX_DEPOSIT) return "One deposit can be at most " + formatMoney(MAX_DEPOSIT) + ".";

    Account& account = accounts[accountIndex];
    if (account.balance + amount > MAX_BALANCE) {
        return "This deposit would go over the account limit.";
    }

    account.balance += amount;
    made = makeTransaction(nextTransactionId(transactions), account.accountNumber,
                           "DEPOSIT", amount, account.balance, 0);
    transactions.push_back(made);
    return "";
}

string withdraw(vector<Account>& accounts, vector<Transaction>& transactions,
                int accountIndex, Paisa amount, Transaction& made) {
    string problem = checkAccountCanUseMoney(accounts, accountIndex);
    if (problem != "") return problem;
    if (amount <= 0) return "Amount must be more than zero.";
    if (amount > MAX_WITHDRAW) return "One withdrawal can be at most " + formatMoney(MAX_WITHDRAW) + ".";

    Account& account = accounts[accountIndex];
    if (amount > account.balance) {
        return "Not enough balance. You have " + formatMoney(account.balance) + ".";
    }

    account.balance -= amount;
    made = makeTransaction(nextTransactionId(transactions), account.accountNumber,
                           "WITHDRAW", amount, account.balance, 0);
    transactions.push_back(made);
    return "";
}

string transfer(vector<Account>& accounts, vector<Transaction>& transactions,
                int fromIndex, int toAccountNumber, Paisa amount, Transaction& made) {
    string problem = checkAccountCanUseMoney(accounts, fromIndex);
    if (problem != "") return problem;

    int toIndex = findAccountByNumber(accounts, toAccountNumber);
    if (toIndex == -1 || accounts[toIndex].role != "customer") {
        return "Receiver account not found.";
    }
    if (toIndex == fromIndex) return "You cannot transfer to your own account.";
    if (accounts[toIndex].locked) return "The receiver account cannot accept money right now.";
    if (amount <= 0) return "Amount must be more than zero.";
    if (amount > MAX_TRANSFER) return "One transfer can be at most " + formatMoney(MAX_TRANSFER) + ".";

    Account& sender = accounts[fromIndex];
    Account& receiver = accounts[toIndex];
    if (amount > sender.balance) {
        return "Not enough balance. You have " + formatMoney(sender.balance) + ".";
    }
    if (receiver.balance + amount > MAX_BALANCE) {
        return "The receiver account cannot accept this amount.";
    }

    // All checks passed: now change both balances together.
    sender.balance -= amount;
    receiver.balance += amount;

    int id = nextTransactionId(transactions);
    made = makeTransaction(id, sender.accountNumber, "TRANSFER_OUT",
                           amount, sender.balance, receiver.accountNumber);
    Transaction received = makeTransaction(id + 1, receiver.accountNumber, "TRANSFER_IN",
                                           amount, receiver.balance, sender.accountNumber);
    transactions.push_back(made);
    transactions.push_back(received);
    return "";
}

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
