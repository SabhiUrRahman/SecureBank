#ifndef BANK_H
#define BANK_H

#include <string>
#include <vector>
#include "types.h"

// Limits per transaction, in paisa.
const Paisa MAX_DEPOSIT = 50000000LL;       // Rs 500,000
const Paisa MAX_WITHDRAW = 5000000LL;       // Rs 50,000
const Paisa MAX_TRANSFER = 10000000LL;      // Rs 100,000
const Paisa MAX_BALANCE = 100000000000LL;   // Rs 1,000,000,000

int findAccountByNumber(const std::vector<Account>& accounts, int accountNumber);
int findAccountByUsername(const std::vector<Account>& accounts, const std::string& username);
int nextAccountNumber(const std::vector<Account>& accounts);
int nextTransactionId(const std::vector<Transaction>& transactions);
int findTransaction(const std::vector<Transaction>& transactions, int id);

// Each returns "" on success, or a message saying why nothing happened.
// On success, 'made' holds the transaction for the receipt.
std::string deposit(std::vector<Account>& accounts, std::vector<Transaction>& transactions,
                    int accountIndex, Paisa amount, Transaction& made);
std::string withdraw(std::vector<Account>& accounts, std::vector<Transaction>& transactions,
                     int accountIndex, Paisa amount, Transaction& made);
std::string transfer(std::vector<Account>& accounts, std::vector<Transaction>& transactions,
                     int fromIndex, int toAccountNumber, Paisa amount, Transaction& made);

std::vector<Transaction> lastTransactions(const std::vector<Transaction>& transactions,
                                          int accountNumber, int count);
Paisa bankTotal(const std::vector<Account>& accounts);
std::string typeLabel(const std::string& type);

#endif
