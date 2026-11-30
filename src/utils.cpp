#include "utils.h"

#include <iostream>
#include <ctime>
#include <cctype>
#include <cstdlib>

#ifdef _WIN32
#include <conio.h>   // _getch: read one key without showing it
#include <io.h>      // _isatty: is the input a real keyboard?
#include <cstdio>
#endif

using namespace std;

string currentDateTime() {
    time_t now = time(0);
    tm local;
#ifdef _MSC_VER
    localtime_s(&local, &now);
#else
    local = *localtime(&now);
#endif
    char buffer[20];
    strftime(buffer, sizeof(buffer), "%Y-%m-%d %H:%M:%S", &local);
    return string(buffer);
}

string toLowerCase(const string& text) {
    string result = text;
    for (size_t i = 0; i < result.size(); i++) {
        result[i] = (char)tolower((unsigned char)result[i]);
    }
    return result;
}

string trim(const string& text) {
    size_t start = text.find_first_not_of(" \t\r\n");
    if (start == string::npos) {
        return "";
    }
    size_t end = text.find_last_not_of(" \t\r\n");
    return text.substr(start, end - start + 1);
}

vector<string> splitLine(const string& line, char separator) {
    vector<string> parts;
    string current = "";
    for (size_t i = 0; i < line.size(); i++) {
        if (line[i] == separator) {
            parts.push_back(current);
            current = "";
        } else {
            current += line[i];
        }
    }
    parts.push_back(current);
    return parts;
}

bool isDigitsOnly(const string& text) {
    if (text.empty()) {
        return false;
    }
    for (size_t i = 0; i < text.size(); i++) {
        if (text[i] < '0' || text[i] > '9') {
            return false;
        }
    }
    return true;
}

// Turns text like "1500", "1500.5" or "1500.50" into paisa.
// Returns false for anything else: letters, minus signs, three decimals...
bool parseMoney(const string& text, Paisa& amount) {
    string rupeesPart = "";
    string paisaPart = "";
    bool seenDot = false;

    for (size_t i = 0; i < text.size(); i++) {
        char c = text[i];
        if (c == '.') {
            if (seenDot) {
                return false;              // two dots
            }
            seenDot = true;
        } else if (c >= '0' && c <= '9') {
            if (seenDot) {
                paisaPart += c;
            } else {
                rupeesPart += c;
            }
        } else {
            return false;                  // letters, spaces, minus sign
        }
    }

    if (rupeesPart.empty()) return false;              // ".50" -> type 0.50
    if (seenDot && paisaPart.empty()) return false;    // "15."
    if (paisaPart.size() > 2) return false;            // "1.234"
    if (rupeesPart.size() > 10) return false;          // far too big

    Paisa rupees = 0;
    for (size_t i = 0; i < rupeesPart.size(); i++) {
        rupees = rupees * 10 + (rupeesPart[i] - '0');
    }

    Paisa paisa = 0;
    if (paisaPart.size() == 1) {
        paisa = (paisaPart[0] - '0') * 10;             // "1500.5" -> 50 paisa
    } else if (paisaPart.size() == 2) {
        paisa = (paisaPart[0] - '0') * 10 + (paisaPart[1] - '0');
    }

    amount = rupees * 100 + paisa;
    return true;
}

// 150050 -> "Rs 1,500.50"
string formatMoney(Paisa amount) {
    string sign = "";
    if (amount < 0) {
        sign = "-";
        amount = -amount;
    }
    Paisa rupees = amount / 100;
    int paisa = (int)(amount % 100);

    string digits = to_string(rupees);
    string withCommas = "";
    int count = 0;
    for (int i = (int)digits.size() - 1; i >= 0; i--) {
        withCommas = digits[i] + withCommas;
        count++;
        if (count % 3 == 0 && i > 0) {
            withCommas = "," + withCommas;
        }
    }

    string paisaText = to_string(paisa);
    if (paisa < 10) {
        paisaText = "0" + paisaText;
    }
    return sign + "Rs " + withCommas + "." + paisaText;
}

// 100002 -> "**0002": receipts and screens never show the full number.
string maskAccount(int accountNumber) {
    string text = to_string(accountNumber);
    for (int i = 0; i < (int)text.size() - 4; i++) {
        text[i] = '*';
    }
    return text;
}

// "Ali Khan" -> "A** K***": enough to check the receiver, not enough to
// collect people's names by trying account numbers.
string maskName(const string& fullName) {
    string result = "";
    bool startOfWord = true;
    for (size_t i = 0; i < fullName.size(); i++) {
        char c = fullName[i];
        if (c == ' ') {
            result += ' ';
            startOfWord = true;
        } else if (startOfWord) {
            result += c;
            startOfWord = false;
        } else {
            result += '*';
        }
    }
    return result;
}

// padNumber(12, 6) -> "000012"
string padNumber(int number, int width) {
    string text = to_string(number);
    while ((int)text.size() < width) {
        text = "0" + text;
    }
    return text;
}

// Text we save in our files must not contain the '|' that separates fields,
// otherwise one name could break (or fake) a whole record.
bool isSafeText(const string& text, int maxLength) {
    if (text.empty() || (int)text.size() > maxLength) {
        return false;
    }
    for (size_t i = 0; i < text.size(); i++) {
        unsigned char c = (unsigned char)text[i];
        if (c == '|' || c < 32 || c > 126) {
            return false;
        }
    }
    return true;
}

// True when a person types the input; false when it comes from a file (the demo script).
static bool inputIsKeyboard() {
#ifdef _WIN32
    return _isatty(_fileno(stdin)) != 0;
#else
    return true;
#endif
}

static string readTypedLine(const string& prompt) {
    cout << prompt;
    string text;
    if (!getline(cin, text)) {
        cout << "\nInput closed. Goodbye.\n";
        exit(0);
    }
    return trim(text);
}

string readLine(const string& prompt) {
    string text = readTypedLine(prompt);
    if (!inputIsKeyboard()) {
        cout << text << "\n";        // show the scripted answer, so the demo reads like a real session
    }
    return text;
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
        cout << "Please enter a number from " << lowest << " to " << highest << ".\n";
    }
}

// Shows * for each character so nobody can read the password over your shoulder.
string readPassword(const string& prompt) {
#ifdef _WIN32
    if (inputIsKeyboard()) {
        cout << prompt;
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

void pressEnterToContinue() {
    readLine("\nPress Enter to continue...");
}

void printLine() {
    cout << string(50, '-') << "\n";
}
