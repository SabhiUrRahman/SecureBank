#include "kyc.h"
#include "config.h"
#include "utils.h"

#include <cctype>

using namespace std;

// Only these characters may appear in a number the user types.
static bool onlyAllowed(const string& text, const string& allowed) {
    for (size_t i = 0; i < text.size(); i++) {
        bool digit = (text[i] >= '0' && text[i] <= '9');
        if (!digit && allowed.find(text[i]) == string::npos) {
            return false;
        }
    }
    return true;
}

// ---------- CNIC ----------

// Accepts "00000-1234567-1" or "0000012345671".
string checkCnic(const string& text, string& clean) {
    const string example = "A CNIC has 13 digits, like 00000-1234567-1.";
    if (!onlyAllowed(text, "-")) {
        return example;
    }
    string digits = keepDigits(text);
    if (digits.size() != 13) {
        return example;
    }
    if (text.find('-') != string::npos &&
        (text.size() != 15 || text[5] != '-' || text[13] != '-')) {
        return example;
    }
    if (digits.substr(0, 5) != DEMO_CNIC_PREFIX) {
        return "This simulation only accepts practice CNIC numbers that start with " +
               DEMO_CNIC_PREFIX + ", so no real person's CNIC is ever stored. Example: 00000-1234567-1";
    }
    clean = digits.substr(0, 5) + "-" + digits.substr(5, 7) + "-" + digits.substr(12, 1);
    return "";
}

// ---------- mobile number ----------

// Accepts "0300-1234567", "03001234567", "0300 1234567" or "+92 300 1234567".
string checkMobile(const string& text, string& clean) {
    const string example = "A mobile number has 11 digits and starts with 03, like 0300-1234567.";
    if (!onlyAllowed(text, "-+ ")) {
        return example;
    }
    string digits = keepDigits(text);
    if (digits.size() == 12 && digits.substr(0, 2) == "92") {
        digits = "0" + digits.substr(2);            // +92 300 ... -> 0300 ...
    }
    if (digits.size() != 11 || digits.substr(0, 2) != "03") {
        return example;
    }
    clean = digits.substr(0, 4) + "-" + digits.substr(4);
    return "";
}

// ---------- dates ----------

bool isLeapYear(int year) {
    return (year % 4 == 0 && year % 100 != 0) || year % 400 == 0;
}

int daysInMonth(int month, int year) {
    if (month == 2) {
        return isLeapYear(year) ? 29 : 28;
    }
    if (month == 4 || month == 6 || month == 9 || month == 11) {
        return 30;
    }
    return 31;
}

// Reads DD-MM-YYYY (or DD/MM/YYYY) and makes sure the date really exists.
bool parseDate(const string& text, int& day, int& month, int& year) {
    if (text.size() != 10) {
        return false;
    }
    bool dash = (text[2] == '-' && text[5] == '-');
    bool slash = (text[2] == '/' && text[5] == '/');
    if (!dash && !slash) {
        return false;
    }
    string dd = text.substr(0, 2);
    string mm = text.substr(3, 2);
    string yyyy = text.substr(6, 4);
    if (!isDigitsOnly(dd) || !isDigitsOnly(mm) || !isDigitsOnly(yyyy)) {
        return false;
    }
    day = stoi(dd);
    month = stoi(mm);
    year = stoi(yyyy);
    if (month < 1 || month > 12 || year < 1900) {
        return false;
    }
    return day >= 1 && day <= daysInMonth(month, year);
}

bool tidyDate(const string& text, string& clean) {
    int day = 0, month = 0, year = 0;
    if (!parseDate(text, day, month, year)) {
        return false;
    }
    clean = padNumber(day, 2) + "-" + padNumber(month, 2) + "-" + to_string(year);
    return true;
}

// Full years between the birth date and the given date.
int ageOn(int birthDay, int birthMonth, int birthYear, int day, int month, int year) {
    int age = year - birthYear;
    if (month < birthMonth || (month == birthMonth && day < birthDay)) {
        age--;                                      // birthday not reached yet this year
    }
    return age;
}

string checkDateOfBirthOn(const string& text, string& clean,
                          int todayDay, int todayMonth, int todayYear) {
    int day = 0, month = 0, year = 0;
    if (!parseDate(text, day, month, year)) {
        return "Please enter a real date as DD-MM-YYYY, for example 15-08-2001.";
    }
    int age = ageOn(day, month, year, todayDay, todayMonth, todayYear);
    if (age < 0) {
        return "The date of birth cannot be in the future.";
    }
    if (age < 18) {
        return "You must be 18 or older to open this account.";
    }
    if (age > 120) {
        return "Please check the year of birth.";
    }
    clean = padNumber(day, 2) + "-" + padNumber(month, 2) + "-" + to_string(year);
    return "";
}

string checkDateOfBirth(const string& text, string& clean) {
    int day = 0, month = 0, year = 0;
    todayDate(day, month, year);
    return checkDateOfBirthOn(text, clean, day, month, year);
}

// ---------- IBAN ----------
// The two check digits let anyone spot a typo in an IBAN: the whole IBAN,
// read as one big number, must leave a remainder of 1 when divided by 97.

// Letters count as numbers in the IBAN check: A=10, B=11, ... Z=35.
static string ibanToDigits(const string& text) {
    string digits = "";
    for (size_t i = 0; i < text.size(); i++) {
        char c = text[i];
        if (c >= '0' && c <= '9') {
            digits += c;
        } else {
            digits += to_string(c - 'A' + 10);
        }
    }
    return digits;
}

// The number is far too big for any int, so we divide one digit at a time,
// the same way long division works on paper.
static int remainderBy97(const string& digits) {
    int remainder = 0;
    for (size_t i = 0; i < digits.size(); i++) {
        remainder = (remainder * 10 + (digits[i] - '0')) % 97;
    }
    return remainder;
}

string makeIban(int accountNumber) {
    string bankPart = IBAN_BANK_CODE + padNumber(accountNumber, 16);
    int remainder = remainderBy97(ibanToDigits(bankPart + "PK00"));
    return "PK" + padNumber(98 - remainder, 2) + bankPart;
}

bool isValidIban(const string& iban) {
    string clean = "";
    for (size_t i = 0; i < iban.size(); i++) {
        if (iban[i] != ' ') {
            clean += (char)toupper((unsigned char)iban[i]);
        }
    }
    if (clean.size() < 15 || clean.size() > 34) {
        return false;
    }
    for (size_t i = 0; i < clean.size(); i++) {
        bool digit = (clean[i] >= '0' && clean[i] <= '9');
        bool letter = (clean[i] >= 'A' && clean[i] <= 'Z');
        if (!digit && !letter) {
            return false;
        }
    }
    string moved = clean.substr(4) + clean.substr(0, 4);   // first 4 characters go to the end
    return remainderBy97(ibanToDigits(moved)) == 1;
}

// "PK36DEMO0000000000100002" -> "PK36 DEMO 0000 0000 0010 0002"
string formatIban(const string& iban) {
    string result = "";
    for (size_t i = 0; i < iban.size(); i++) {
        if (i > 0 && i % 4 == 0) {
            result += ' ';
        }
        result += iban[i];
    }
    return result;
}

// ---------- account types ----------

bool isValidAccountType(const string& type) {
    return type == "asaan" || type == "current";
}

string accountTypeLabel(const string& type) {
    if (type == "asaan") return "Asaan account";
    if (type == "current") return "Current account";
    return "-";
}
