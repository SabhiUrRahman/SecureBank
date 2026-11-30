#include "receipt.h"
#include "bank.h"
#include "storage.h"
#include "utils.h"

#include <fstream>
#include <sstream>

using namespace std;

string receiptFileName(int transactionId) {
    return RECEIPTS_FOLDER + "receipt_" + padNumber(transactionId, 6) + ".txt";
}

// One "Label : value" line. The label is padded so all the colons line up.
static string field(const string& label, const string& value) {
    string padded = label;
    while (padded.size() < 14) {
        padded += ' ';
    }
    return padded + ": " + value + "\n";
}

string buildReceipt(const Account& account, const Transaction& t) {
    string line(50, '=');
    stringstream out;
    out << line << "\n";
    out << "                SECUREBANK RECEIPT\n";
    out << "        (learning project, not a real bank)\n";
    out << line << "\n";
    out << field("Receipt No", padNumber(t.id, 6));
    out << field("Date & Time", t.dateTime);
    out << field("Account", maskAccount(t.accountNumber) + " (" + account.fullName + ")");
    out << field("Type", typeLabel(t.type));
    out << field("Amount", formatMoney(t.amount));
    if (t.type == "TRANSFER_OUT") {
        out << field("To Account", maskAccount(t.otherAccount));
    } else if (t.type == "TRANSFER_IN") {
        out << field("From Account", maskAccount(t.otherAccount));
    }
    out << field("Balance After", formatMoney(t.balanceAfter));
    out << string(50, '-') << "\n";
    out << "To check this receipt: SecureBank > Verify a receipt\n";
    out << line << "\n";
    return out.str();
}

bool saveReceipt(const string& fileName, const string& text) {
    ofstream file(fileName);
    if (!file.is_open()) {
        return false;
    }
    file << text;
    return file.good();
}

// Finds "Label : value" in the receipt lines and returns the value.
static string readField(const vector<string>& lines, const string& label) {
    for (size_t i = 0; i < lines.size(); i++) {
        size_t colon = lines[i].find(':');
        if (colon != string::npos && trim(lines[i].substr(0, colon)) == label) {
            return trim(lines[i].substr(colon + 1));
        }
    }
    return "";
}

static string mismatch(const string& what, const string& onReceipt, const string& inRecords) {
    return what + " was changed. Receipt says \"" + onReceipt +
           "\", bank records say \"" + inRecords + "\".";
}

string verifyReceipt(const string& fileName, const vector<Transaction>& transactions) {
    ifstream file(fileName);
    if (!file.is_open()) {
        return "Receipt file not found: " + fileName;
    }
    vector<string> lines;
    string line;
    while (getline(file, line)) {
        lines.push_back(line);
    }

    string number = readField(lines, "Receipt No");
    if (!isDigitsOnly(number) || number.size() > 9) {
        return "This file does not look like a SecureBank receipt.";
    }
    int index = findTransaction(transactions, stoi(number));
    if (index == -1) {
        return "No transaction with receipt number " + number + " exists. The receipt is fake.";
    }
    const Transaction& t = transactions[index];

    // The receipt is only trusted if every value matches what the bank saved.
    string value = readField(lines, "Date & Time");
    if (value != t.dateTime) return mismatch("Date & Time", value, t.dateTime);

    value = readField(lines, "Account");
    if (value.find(maskAccount(t.accountNumber)) != 0) {
        return mismatch("Account", value, maskAccount(t.accountNumber));
    }

    value = readField(lines, "Type");
    if (value != typeLabel(t.type)) return mismatch("Type", value, typeLabel(t.type));

    value = readField(lines, "Amount");
    if (value != formatMoney(t.amount)) return mismatch("Amount", value, formatMoney(t.amount));

    if (t.type == "TRANSFER_OUT" || t.type == "TRANSFER_IN") {
        string label = (t.type == "TRANSFER_OUT") ? "To Account" : "From Account";
        value = readField(lines, label);
        if (value != maskAccount(t.otherAccount)) {
            return mismatch(label, value, maskAccount(t.otherAccount));
        }
    }

    value = readField(lines, "Balance After");
    if (value != formatMoney(t.balanceAfter)) {
        return mismatch("Balance After", value, formatMoney(t.balanceAfter));
    }
    return "";
}
