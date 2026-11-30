#include "utils.h"

#include <ctime>
#include <cctype>

using namespace std;

// A moment in time (seconds since 1970, like time(0)) in the computer's time zone.
static tm toLocal(time_t moment) {
    tm local;
#ifdef _MSC_VER
    localtime_s(&local, &moment);
#else
    local = *localtime(&moment);
#endif
    return local;
}

// Today's date and time from the computer's clock.
static tm nowLocal() {
    return toLocal(time(0));
}

string formatTime(long long secondsSince1970) {
    tm local = toLocal((time_t)secondsSince1970);
    char buffer[20];
    strftime(buffer, sizeof(buffer), "%Y-%m-%d %H:%M", &local);
    return string(buffer);
}

string currentDateTime() {
    tm local = nowLocal();
    char buffer[20];
    strftime(buffer, sizeof(buffer), "%Y-%m-%d %H:%M:%S", &local);
    return string(buffer);
}

void todayDate(int& day, int& month, int& year) {
    tm local = nowLocal();
    day = local.tm_mday;
    month = local.tm_mon + 1;       // tm_mon counts months from 0
    year = local.tm_year + 1900;    // tm_year counts years from 1900
}

string toLowerCase(const string& text) {
    string result = text;
    for (size_t i = 0; i < result.size(); i++) {
        result[i] = (char)tolower((unsigned char)result[i]);
    }
    return result;
}

string toUpperCase(const string& text) {
    string result = text;
    for (size_t i = 0; i < result.size(); i++) {
        result[i] = (char)toupper((unsigned char)result[i]);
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

// "0300-123 4567" -> "03001234567"
string keepDigits(const string& text) {
    string digits = "";
    for (size_t i = 0; i < text.size(); i++) {
        if (text[i] >= '0' && text[i] <= '9') {
            digits += text[i];
        }
    }
    return digits;
}

// Hides every digit except the last 'keep' digits. Dashes stay where they are.
// ("00000-1234567-1", 4) -> "*****-***4567-1"
string maskDigits(const string& text, int keep) {
    int digitsLeft = (int)keepDigits(text).size();
    string result = text;
    for (size_t i = 0; i < result.size(); i++) {
        if (result[i] >= '0' && result[i] <= '9') {
            if (digitsLeft > keep) {
                result[i] = '*';
            }
            digitsLeft--;
        }
    }
    return result;
}

// 100002 -> "**0002": receipts and screens never show the full number.
string maskAccount(int accountNumber) {
    return maskDigits(to_string(accountNumber), 4);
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

// Splits text into lines of at most 'width' characters, breaking between words.
vector<string> wrapText(const string& text, int width) {
    vector<string> lines;
    vector<string> words = splitLine(text, ' ');
    string line = "";
    for (size_t i = 0; i < words.size(); i++) {
        if (words[i].empty()) {
            continue;
        }
        if (line.empty()) {
            line = words[i];
        } else if ((int)(line.size() + 1 + words[i].size()) <= width) {
            line += " " + words[i];
        } else {
            lines.push_back(line);
            line = words[i];
        }
    }
    if (!line.empty()) {
        lines.push_back(line);
    }
    return lines;
}
