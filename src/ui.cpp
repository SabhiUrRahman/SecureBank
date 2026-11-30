#include "ui.h"
#include "utils.h"
#include "security.h"

#include <iostream>
#include <cstdlib>
#include <ctime>

#ifdef _WIN32
#include <conio.h>   // _getch: read one key without showing it
#include <io.h>      // _isatty: is the input a real keyboard?
#include <cstdio>
#endif

using namespace std;

// ---------- reading input ----------

// True when a person types the input; false when it comes from a file (the demo script).
static bool inputIsKeyboard() {
#ifdef _WIN32
    return _isatty(_fileno(stdin)) != 0;
#else
    return true;
#endif
}

// How many seconds the user took to answer the last question. The screens use
// it to log out someone who walked away from an open session.
static long long lastAnswerSeconds = 0;

long long secondsLastAnswerTook() {
    return lastAnswerSeconds;
}

static string readTypedLine(const string& prompt) {
    cout << prompt;
    time_t asked = time(0);
    string text;
    if (!getline(cin, text)) {
        cout << "\nInput closed. Goodbye.\n";
        exit(0);
    }
    lastAnswerSeconds = (long long)(time(0) - asked);
    return trim(text);
}

string readLine(const string& prompt) {
    string text = readTypedLine(prompt);
    if (!inputIsKeyboard()) {
        cout << text << "\n";        // show the scripted answer, so the demo reads like a real session
    }
    return text;
}

// Shows * for each character so nobody can read the password over your shoulder.
string readPassword(const string& prompt) {
#ifdef _WIN32
    if (inputIsKeyboard()) {
        cout << prompt;
        time_t asked = time(0);
        string password = "";
        while (true) {
            int ch = _getch();
            if (ch == '\r' || ch == '\n') {
                break;
            } else if (ch == '\b') {
                if (!password.empty()) {
                    password.erase(password.size() - 1);
                    cout << "\b \b";
                }
            } else if (ch == 0 || ch == 224) {
                _getch();                 // arrow keys send two codes: ignore them
            } else if (ch >= 32 && ch <= 126) {
                password += (char)ch;
                cout << '*';
            }
        }
        cout << "\n";
        lastAnswerSeconds = (long long)(time(0) - asked);
        return password;
    }
#endif
    // Input comes from a file (the demo script): show stars, never the password.
    string password = readTypedLine(prompt);
    if (!inputIsKeyboard()) {
        cout << string(password.size(), '*') << "\n";
    }
    return password;
}

int readMenuChoice(const string& prompt, int lowest, int highest) {
    while (true) {
        string text = readLine(prompt);
        if (isDigitsOnly(text) && text.size() <= 3) {
            int choice = stoi(text);
            if (choice >= lowest && choice <= highest) {
                return choice;
            }
        }
        showError("Please enter a number from " + to_string(lowest) + " to " + to_string(highest) + ".");
    }
}

// ---------- asking until the answer makes sense ----------

bool askYesNo(const string& question) {
    while (true) {
        string answer = toLowerCase(readLine(question + " (y/n): "));
        if (answer == "y" || answer == "yes") {
            return true;
        }
        if (answer == "n" || answer == "no") {
            return false;
        }
        showError("Please type y for yes or n for no.");
    }
}

bool askAmount(const string& prompt, Paisa& amount) {
    while (true) {
        string text = readLine(prompt);
        if (text == "0") {
            return false;
        }
        if (parseMoney(text, amount) && amount > 0) {
            return true;
        }
        showError("Please enter an amount like 1500 or 1500.50 (0 to cancel).");
    }
}

bool askNumber(const string& prompt, int& number) {
    while (true) {
        string text = readLine(prompt);
        if (text == "0") {
            return false;
        }
        if (isDigitsOnly(text) && text.size() <= 9) {
            number = stoi(text);
            return true;
        }
        showError("Please enter digits only (0 to cancel).");
    }
}

string askNewPassword(const string& username) {
    while (true) {
        string password = readPassword("Password: ");
        string problem = checkPasswordRules(password, username);
        if (problem != "") {
            showError(problem);
            continue;
        }
        string again = readPassword("Type the password again: ");
        if (again != password) {
            showError("The two passwords are not the same. Try again.");
            continue;
        }
        return password;
    }
}

string askNewPin() {
    while (true) {
        string pin = readPassword("Transaction PIN (4 digits): ");
        string problem = checkPinRules(pin);
        if (problem != "") {
            showError(problem);
            continue;
        }
        string again = readPassword("Type the PIN again: ");
        if (again != pin) {
            showError("The two PINs are not the same. Try again.");
            continue;
        }
        return pin;
    }
}

// ---------- showing things ----------

void printLine() {
    cout << string(50, '-') << "\n";
}

void printTitle(const string& title) {
    cout << "\n";
    printLine();
    cout << "  " << title << "\n";
    printLine();
}

// Prints a numbered list and returns the number the user picked.
int showMenu(const string& title, const vector<string>& options) {
    printTitle(title);
    for (size_t i = 0; i < options.size(); i++) {
        cout << (i + 1) << ". " << options[i] << "\n";
    }
    return readMenuChoice("Choose: ", 1, (int)options.size());
}

void showInfo(const string& message) {
    cout << message << "\n";
}

void showError(const string& message) {
    cout << "[!] " << message << "\n";
}

// Adds spaces after the text until it is 'width' characters long.
static string padRight(const string& text, int width) {
    int spaces = width - (int)text.size();
    if (spaces < 0) {
        spaces = 0;
    }
    return text + string(spaces, ' ');
}

// There is no real phone, so an SMS is drawn on screen like a phone notification.
void showSms(const string& mobile, const string& message) {
    const int width = 44;
    string border = "  +" + string(width + 2, '-') + "+\n";
    cout << "\n" << border;
    cout << "  | " << padRight("SMS to " + maskDigits(mobile, 4) + " (simulated phone)", width) << " |\n";
    cout << "  | " << padRight("", width) << " |\n";
    vector<string> lines = wrapText(message, width);
    for (size_t i = 0; i < lines.size(); i++) {
        cout << "  | " << padRight(lines[i], width) << " |\n";
    }
    cout << border << "\n";
}

void pressEnterToContinue() {
    readLine("\nPress Enter to continue...");
}
