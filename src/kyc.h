#ifndef KYC_H
#define KYC_H

#include <string>

// KYC means "Know Your Customer": the checks a bank does on the details
// people give when they open an account. Each check returns "" when the
// value is fine (and puts the tidy version in 'clean'), or a message.

std::string checkCnic(const std::string& text, std::string& clean);         // -> 00000-1234567-1
std::string checkMobile(const std::string& text, std::string& clean);       // -> 0300-1234567
std::string checkDateOfBirth(const std::string& text, std::string& clean);  // -> 15-08-2001, 18+
std::string checkDateOfBirthOn(const std::string& text, std::string& clean,
                               int todayDay, int todayMonth, int todayYear);

// Dates
bool isLeapYear(int year);
int daysInMonth(int month, int year);
bool parseDate(const std::string& text, int& day, int& month, int& year);  // DD-MM-YYYY
bool tidyDate(const std::string& text, std::string& clean);                // any real date -> DD-MM-YYYY
int ageOn(int birthDay, int birthMonth, int birthYear, int day, int month, int year);

// IBAN: PK + 2 check digits + 4-letter bank code + 16-digit account number
std::string makeIban(int accountNumber);
bool isValidIban(const std::string& iban);
std::string formatIban(const std::string& iban);                            // groups of 4

// Account types
bool isValidAccountType(const std::string& type);
std::string accountTypeLabel(const std::string& type);

#endif
