#ifndef UTILS_H
#define UTILS_H

#include <string>
#include <vector>
#include "types.h"

// Small text and number helpers used everywhere.
// None of them read the keyboard or print anything, so the tests can check them.

std::string currentDateTime();
std::string toLowerCase(const std::string& text);
std::string toUpperCase(const std::string& text);
std::string trim(const std::string& text);
std::vector<std::string> splitLine(const std::string& line, char separator);
bool isDigitsOnly(const std::string& text);

bool parseMoney(const std::string& text, Paisa& amount);   // "1500.50" -> 150050
std::string formatMoney(Paisa amount);                     // 150050 -> "Rs 1,500.50"

std::string maskAccount(int accountNumber);                // 100002 -> "**0002"
std::string maskName(const std::string& fullName);         // "Ali Khan" -> "A** K***"
std::string padNumber(int number, int width);              // (12, 6) -> "000012"
bool isSafeText(const std::string& text, int maxLength);

#endif
