#ifndef STATEMENT_H
#define STATEMENT_H

#include <string>
#include <vector>
#include "types.h"

// Account statements for a date range. Days are written "YYYY-MM-DD", the same
// way transaction times start, so they can be compared as plain text.

std::string dayFromDate(const std::string& ddmmyyyy);       // "15-08-2001" -> "2001-08-15", "" if not a date
std::string dateFromDay(const std::string& day);            // "2001-08-15" -> "15-08-2001"

std::vector<Transaction> transactionsBetween(const std::vector<Transaction>& transactions,
                                             int accountNumber, const std::string& fromDay,
                                             const std::string& toDay);
// The balance at the start of 'fromDay' (after the last transaction before it).
Paisa balanceBefore(const std::vector<Transaction>& transactions, int accountNumber, const std::string& fromDay);

std::string buildStatement(const Account& account, const std::vector<Transaction>& transactions,
                           const std::string& fromDay, const std::string& toDay);
std::string statementFileName(int accountNumber, const std::string& fromDay, const std::string& toDay);

#endif
