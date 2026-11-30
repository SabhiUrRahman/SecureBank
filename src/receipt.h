#ifndef RECEIPT_H
#define RECEIPT_H

#include <string>
#include <vector>
#include "types.h"

std::string receiptFileName(int transactionId);
std::string buildReceipt(const Account& account, const Transaction& transaction);
bool saveReceipt(const std::string& fileName, const std::string& text);

// Reads a receipt file and compares it with the bank's own records.
// Returns "" when the receipt matches, or a message saying what was changed.
std::string verifyReceipt(const std::string& fileName, const std::vector<Transaction>& transactions);

#endif
