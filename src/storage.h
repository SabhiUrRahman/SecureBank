#ifndef STORAGE_H
#define STORAGE_H

#include <string>
#include <vector>
#include "types.h"

// All data lives in plain text files, one record per line, fields split by '|'.
const std::string ACCOUNTS_FILE = "data/accounts.txt";
const std::string TRANSACTIONS_FILE = "data/transactions.txt";
const std::string ACTIVITY_FILE = "data/activity_log.txt";
const std::string PAYEES_FILE = "data/payees.txt";
const std::string ALERTS_FILE = "data/alerts.txt";
const std::string RECEIPTS_FOLDER = "receipts/";

bool foldersAreWritable();

// Load functions return the number of damaged lines they had to skip.
int loadAccounts(std::vector<Account>& accounts);
int loadTransactions(std::vector<Transaction>& transactions);

bool saveAccounts(const std::vector<Account>& accounts);
bool saveTransactions(const std::vector<Transaction>& transactions);
int loadPayees(std::vector<Beneficiary>& payees);
bool savePayees(const std::vector<Beneficiary>& payees);
int loadAlerts(std::vector<Alert>& alerts);
bool saveAlerts(const std::vector<Alert>& alerts);

// Load or save everything at once.
int loadBank(BankData& bank);
bool saveBank(const BankData& bank);

// The activity log records who did what and when. It never stores passwords.
void logActivity(const std::string& event, const std::string& username);
std::vector<std::string> lastActivityLines(int count);

#endif
