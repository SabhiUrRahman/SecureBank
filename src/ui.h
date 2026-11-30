#ifndef UI_H
#define UI_H

#include <string>
#include <vector>
#include "types.h"

// Everything that reads the keyboard or prints to the screen lives here,
// so every screen asks and shows things the same way.

// Reading input
std::string readLine(const std::string& prompt);
long long secondsLastAnswerTook();        // how long the user took to answer the last question
std::string readPassword(const std::string& prompt);        // shows * for each character
int readMenuChoice(const std::string& prompt, int lowest, int highest);

// Asking again until the answer makes sense. Where offered, typing 0 cancels (returns false).
bool askYesNo(const std::string& question);
bool askAmount(const std::string& prompt, Paisa& amount);
bool askNumber(const std::string& prompt, int& number);
std::string askNewPassword(const std::string& username);    // asks twice and checks the rules
std::string askNewPin();                                    // 4-digit transaction PIN, asked twice

// Showing things
void printLine();
void printTitle(const std::string& title);
int showMenu(const std::string& title, const std::vector<std::string>& options);
void showInfo(const std::string& message);
void showError(const std::string& message);
void showSms(const std::string& mobile, const std::string& message);   // the simulated phone
void pressEnterToContinue();

#endif
