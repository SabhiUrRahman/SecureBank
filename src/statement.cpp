#include "statement.h"
#include "bank.h"
#include "config.h"
#include "kyc.h"
#include "storage.h"
#include "utils.h"

#include <iomanip>
#include <sstream>

using namespace std;

string dayFromDate(const string& ddmmyyyy) {
    string clean = "";
    if (!tidyDate(ddmmyyyy, clean)) {
        return "";
    }
    // clean is DD-MM-YYYY
    return clean.substr(6, 4) + "-" + clean.substr(3, 2) + "-" + clean.substr(0, 2);
}

string dateFromDay(const string& day) {
    if (day.size() != 10) {
        return day;
    }
    return day.substr(8, 2) + "-" + day.substr(5, 2) + "-" + day.substr(0, 4);
}

vector<Transaction> transactionsBetween(const vector<Transaction>& transactions, int accountNumber,
                                        const string& fromDay, const string& toDay) {
    vector<Transaction> found;
    for (size_t i = 0; i < transactions.size(); i++) {
        const Transaction& t = transactions[i];
        string day = t.dateTime.substr(0, 10);
        if (t.accountNumber == accountNumber && day >= fromDay && day <= toDay) {
            found.push_back(t);
        }
    }
    return found;
}

Paisa balanceBefore(const vector<Transaction>& transactions, int accountNumber, const string& fromDay) {
    Paisa balance = 0;
    for (size_t i = 0; i < transactions.size(); i++) {
        const Transaction& t = transactions[i];
        if (t.accountNumber == accountNumber && t.dateTime.substr(0, 10) < fromDay) {
            balance = t.balanceAfter;           // transactions are kept in time order
        }
    }
    return balance;
}

static bool isMoneyIn(const Transaction& t) {
    return t.type == "DEPOSIT" || t.type == "TRANSFER_IN";
}

static string details(const Transaction& t) {
    if (t.type == "TRANSFER_OUT") return "Transfer to " + maskAccount(t.otherAccount);
    if (t.type == "TRANSFER_IN") return "Transfer from " + maskAccount(t.otherAccount);
    return typeLabel(t.type);
}

string buildStatement(const Account& account, const vector<Transaction>& transactions,
                      const string& fromDay, const string& toDay) {
    vector<Transaction> list = transactionsBetween(transactions, account.accountNumber, fromDay, toDay);
    Paisa opening = balanceBefore(transactions, account.accountNumber, fromDay);
    Paisa moneyIn = 0;
    Paisa moneyOut = 0;

    string line(84, '=');
    stringstream out;
    out << line << "\n";
    out << "  " << toUpperCase(BANK_NAME) << " ACCOUNT STATEMENT   *** DEMO ONLY - NOT A REAL STATEMENT ***\n";
    out << line << "\n";
    out << "Account         : " << maskAccount(account.accountNumber) << " (" << account.fullName << ")\n";
    out << "Account type    : " << accountTypeLabel(account.accountType) << "\n";
    out << "Period          : " << dateFromDay(fromDay) << " to " << dateFromDay(toDay) << "\n";
    out << "Opening balance : " << formatMoney(opening) << "\n";
    out << string(84, '-') << "\n";
    out << left << setw(21) << "Date & Time" << setw(23) << "Details"
        << right << setw(14) << "Money in" << setw(14) << "Money out" << setw(12) << "Balance" << "\n";
    for (size_t i = 0; i < list.size(); i++) {
        const Transaction& t = list[i];
        string in = "", outText = "";
        if (isMoneyIn(t)) {
            in = formatMoney(t.amount);
            moneyIn += t.amount;
        } else {
            outText = formatMoney(t.amount);
            moneyOut += t.amount;
        }
        out << left << setw(21) << t.dateTime << setw(23) << details(t)
            << right << setw(14) << in << setw(14) << outText << setw(12) << formatMoney(t.balanceAfter).substr(3) << "\n";
    }
    if (list.empty()) {
        out << "No transactions in this period.\n";
    }
    out << string(84, '-') << "\n";
    out << "Total money in  : " << formatMoney(moneyIn) << "\n";
    out << "Total money out : " << formatMoney(moneyOut) << "\n";
    out << "Closing balance : " << formatMoney(opening + moneyIn - moneyOut) << "\n";
    out << "Transactions    : " << list.size() << "\n";
    out << line << "\n";
    return out.str();
}

string statementFileName(int accountNumber, const string& fromDay, const string& toDay) {
    return STATEMENTS_FOLDER + "statement_" + to_string(accountNumber) + "_" + fromDay + "_" + toDay + ".txt";
}
