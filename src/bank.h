#ifndef BANK_H
#define BANK_H

#include <string>
#include <vector>
#include "types.h"

// Limits depend on the account type (our own numbers, not a real bank's).
Limits limitsFor(const std::string& accountType);

// Raising a daily limit takes effect only after this wait, so someone who got
// into an account cannot raise the limit and empty it at once. Lowering is instant.
const long long LIMIT_RAISE_WAIT_SECONDS = 2 * 60 * 60;   // 2 hours

// Finding things. Each returns -1 when nothing is found.
int findAccountByNumber(const std::vector<Account>& accounts, int accountNumber);
int findAccountByUsername(const std::vector<Account>& accounts, const std::string& username);
int findAccountByCnic(const std::vector<Account>& accounts, const std::string& cnic);
int findTransaction(const std::vector<Transaction>& transactions, int id);
int nextAccountNumber(const std::vector<Account>& accounts, const std::string& role);
int nextTransactionId(const std::vector<Transaction>& transactions);
bool hasCustomers(const std::vector<Account>& accounts);

// Balance minus money on hold for a staff check.
Paisa availableBalance(const Account& account);

// Daily limit
Paisa spentOn(const std::vector<Transaction>& transactions, int accountNumber, const std::string& day);  // day: "YYYY-MM-DD"
Paisa dailyLeft(const std::vector<Account>& accounts, const std::vector<Transaction>& transactions, int accountIndex);
// Lower: at once. Raise: waits LIMIT_RAISE_WAIT_SECONDS. 'raisedLater' tells which happened.
std::string changeDailyLimit(Account& account, Paisa newLimit, long long now, bool& raisedLater);
bool applyPendingLimit(Account& account, long long now);   // true when a waiting raise starts now

// Checks. Each returns "" when the action is allowed, or the reason it is not.
// Screens call them to warn the user early; the money functions below call
// them again before changing anything, so no check can ever be skipped.
std::string checkDeposit(const std::vector<Account>& accounts, int accountIndex, Paisa amount);
std::string checkWithdraw(const std::vector<Account>& accounts, const std::vector<Transaction>& transactions,
                          int accountIndex, Paisa amount);
std::string checkReceiver(const std::vector<Account>& accounts, int fromIndex, int toAccountNumber);
std::string checkTransfer(const std::vector<Account>& accounts, const std::vector<Transaction>& transactions,
                          int fromIndex, int toAccountNumber, Paisa amount);

// Money actions. Each returns "" on success, or the reason nothing happened.
// On success, 'made' holds the transaction for the receipt.
std::string deposit(std::vector<Account>& accounts, std::vector<Transaction>& transactions,
                    int accountIndex, Paisa amount, Transaction& made);
std::string withdraw(std::vector<Account>& accounts, std::vector<Transaction>& transactions,
                     int accountIndex, Paisa amount, Transaction& made);
std::string transfer(std::vector<Account>& accounts, std::vector<Transaction>& transactions,
                     int fromIndex, int toAccountNumber, Paisa amount, Transaction& made);
// Only for a held transfer after two staff members approved it (see review.cpp).
std::string transferApproved(std::vector<Account>& accounts, std::vector<Transaction>& transactions,
                             int fromIndex, int toAccountNumber, Paisa amount, Transaction& made);

// Reports
std::vector<Transaction> lastTransactions(const std::vector<Transaction>& transactions,
                                          int accountNumber, int count);
Paisa bankTotal(const std::vector<Account>& accounts);
std::string typeLabel(const std::string& type);

#endif
