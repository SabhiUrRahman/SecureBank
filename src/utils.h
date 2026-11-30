#ifndef UTILS_H
#define UTILS_H

#include <string>
#include <vector>
#include "types.h"

// Text and number helpers
std::string currentDateTime();
std::string toLowerCase(const std::string& text);
std::string trim(const std::string& text);
std::vector<std::string> splitLine(const std::string& line, char separator);
bool isDigitsOnly(const std::string& text);
bool parseMoney(const std::string& text, Paisa& amount);
std::string formatMoney(Paisa amount);
std::string maskAccount(int accountNumber);
std::string maskName(const std::string& fullName);
std::string padNumber(int number, int width);
bool isSafeText(const std::string& text, int maxLength);

// Keyboard input helpers
std::string readLine(const std::string& prompt);
int readMenuChoice(const std::string& prompt, int lowest, int highest);
std::string readPassword(const std::string& prompt);
void pressEnterToContinue();
void printLine();

#endif
