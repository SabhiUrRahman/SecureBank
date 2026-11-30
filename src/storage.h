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
const std::string HELD_FILE = "data/held_transfers.txt";
const std::string APPROVALS_FILE = "data/approvals.txt";
const std::string COMPLAINTS_FILE = "data/complaints.txt";
const std::string DEVICE_FILE = "data/this_device.txt";
const std::string LOG_SEAL_FILE = "data/activity_log_seal.txt";
const std::string STATEMENTS_FOLDER = "statements/";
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
int loadHeld(std::vector<HeldTransfer>& held);
bool saveHeld(const std::vector<HeldTransfer>& held);
int loadApprovals(std::vector<Approval>& approvals);
bool saveApprovals(const std::vector<Approval>& approvals);
int loadComplaints(std::vector<Complaint>& complaints);
bool saveComplaints(const std::vector<Complaint>& complaints);

// Device ID of this computer (simulates the phone the app is installed on).
std::string loadOrCreateDeviceId();
std::string newDeviceId();          // a fresh random ID, for "switch to another phone"

// Load or save everything at once.
int loadBank(BankData& bank);
bool saveBank(const BankData& bank);

// The activity log records who did what and when. It never stores passwords.
// Each line is sealed with a SHA-256 hash chain, so editing an old line is detected.
void logActivity(const std::string& event, const std::string& username);
std::vector<std::string> lastActivityLines(int count);

// "" when every seal matches; otherwise which line is wrong. Lines written before
// phase 6 (no seal) are allowed only at the top and counted in 'olderLines'.
std::string checkActivityLog(int& sealedLines, int& olderLines);
// The same check on lines in memory (used by the tests).
std::string checkLogLines(const std::vector<std::string>& lines, bool hasSealFile,
                          const std::string& sealFileSeal, long long sealFileCount,
                          int& sealedLines, int& olderLines);
std::string sealOf(const std::string& previousSeal, const std::string& content);
extern const std::string FIRST_SEAL;

#endif
