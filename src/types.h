#ifndef TYPES_H
#define TYPES_H

#include <string>
#include <vector>

// Money is stored in paisa (1 rupee = 100 paisa) as a whole number.
// A double cannot hold values like 0.10 exactly, so money kept in a
// double slowly picks up rounding errors. Whole paisa never do.
typedef long long Paisa;

struct Account {
    int accountNumber;
    std::string username;
    std::string fullName;
    std::string salt;          // random text mixed into the password before hashing
    std::string passwordHash;  // we never store the password itself
    std::string role;          // "customer" or "admin"
    int failedLogins;          // wrong passwords in a row
    bool locked;               // true after too many wrong passwords
    Paisa balance;
    std::string createdAt;
};

struct Transaction {
    int id;                    // also the receipt number
    int accountNumber;
    std::string type;          // DEPOSIT, WITHDRAW, TRANSFER_OUT, TRANSFER_IN
    Paisa amount;
    Paisa balanceAfter;
    int otherAccount;          // the other side of a transfer, 0 otherwise
    std::string dateTime;
};

// Everything the bank keeps, passed around together.
struct BankData {
    std::vector<Account> accounts;
    std::vector<Transaction> transactions;
};

#endif
