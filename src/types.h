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
    bool locked;               // true after too many wrong passwords or PINs
    Paisa balance;
    std::string createdAt;

    // Customer details (empty for the admin)
    std::string cnic;          // practice numbers only: 00000-1234567-1
    std::string dateOfBirth;   // DD-MM-YYYY
    std::string mobile;        // 03xx-xxxxxxx
    std::string accountType;   // "asaan" or "current"
    std::string pinSalt;
    std::string pinHash;       // 4-digit transaction PIN, hashed like the password
    int failedPins;            // wrong PINs in a row
    bool verified;             // false until a bank officer checks the CNIC
    std::string lastLogin;     // date and time of the last full login, "" before the first

    // Daily limit: the most that may leave the account in one day (withdrawals + transfers)
    Paisa dailyLimit;
    Paisa pendingLimit;        // a higher limit waiting for its 2-hour delay, 0 if none
    long long pendingLimitAt;  // when the pending limit starts, from time(0)
};

// A saved receiver ("payee" or "beneficiary"). Money can only be sent to saved payees.
struct Beneficiary {
    int ownerAccount;          // who saved this payee
    int payeeAccount;          // the account money goes to
    std::string nickname;      // the owner's own name for the payee, like "Sara"
    std::string addedAt;
};

// A message for the customer, like the SMS a bank sends after every transaction.
struct Alert {
    int accountNumber;
    std::string dateTime;
    std::string message;       // never contains a password, PIN or one-time code
    bool read;
};

// A one-time code (OTP) waiting to be typed in. It lives only in memory and
// is never written to a file or a log.
struct OtpState {
    std::string code;
    long long sentAt;          // seconds, from time(0)
    int triesLeft;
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

// What a person fills in to open an account.
struct AccountForm {
    std::string fullName;
    std::string cnic;
    std::string dateOfBirth;
    std::string mobile;
    std::string accountType;
    std::string username;
    std::string password;
    std::string pin;
};

// The most an account may move, set by its account type.
struct Limits {
    Paisa maxDeposit;
    Paisa maxWithdraw;
    Paisa maxTransfer;
    Paisa maxBalance;
    Paisa defaultDaily;        // daily limit a new account starts with
    Paisa maxDaily;            // highest daily limit a customer may choose
};

// Everything the bank keeps, passed around together.
struct BankData {
    std::vector<Account> accounts;
    std::vector<Transaction> transactions;
    std::vector<Beneficiary> payees;
    std::vector<Alert> alerts;
};

#endif
