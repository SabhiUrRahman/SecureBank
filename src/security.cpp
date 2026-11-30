#include "security.h"
#include "utils.h"

#include <cstdlib>

using namespace std;

// LEARNING VERSION.
// Real systems hash passwords with a tested library (Argon2id or bcrypt).
// This file shows the same ideas with code a first-semester student can read:
//   1. never store the password, only a hash of it;
//   2. add a random salt, so two people with the same password get different hashes;
//   3. hash many times, so every guess costs an attacker more time.
// FNV-1a is a simple hash, not a security hash. Do not use this file in a real product.

static string toHex(unsigned long long value) {
    const char digits[] = "0123456789abcdef";
    string hex = "";
    for (int i = 0; i < 16; i++) {
        hex = digits[value % 16] + hex;
        value = value / 16;
    }
    return hex;
}

static unsigned long long fnv1a(const string& text, unsigned long long hash) {
    for (size_t i = 0; i < text.size(); i++) {
        hash = hash ^ (unsigned char)text[i];
        hash = hash * 1099511628211ULL;
    }
    return hash;
}

// rand() is fine for a class project. Real code needs a cryptographic random source.
string makeSalt() {
    const char digits[] = "0123456789abcdef";
    string salt = "";
    for (int i = 0; i < 16; i++) {
        salt += digits[rand() % 16];
    }
    return salt;
}

string hashPassword(const string& password, const string& salt) {
    unsigned long long hash = 14695981039346656037ULL;
    hash = fnv1a(salt + ":" + password, hash);
    for (int round = 1; round < HASH_ROUNDS; round++) {
        hash = fnv1a(toHex(hash) + salt, hash);
    }
    return toHex(hash);
}

bool passwordMatches(const string& password, const string& salt, const string& storedHash) {
    return hashPassword(password, salt) == storedHash;
}

string checkUsernameRules(const string& username) {
    if (username.size() < 4 || username.size() > 20) {
        return "Username must be 4 to 20 characters long.";
    }
    for (size_t i = 0; i < username.size(); i++) {
        char c = username[i];
        bool letter = (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z');
        bool digit = (c >= '0' && c <= '9');
        if (!letter && !digit && c != '_') {
            return "Username can only use letters, digits and _ (underscore).";
        }
    }
    return "";
}

string checkPasswordRules(const string& password, const string& username) {
    if (password.size() < 8) {
        return "Password must be at least 8 characters long.";
    }
    if (password.size() > 64) {
        return "Password must be at most 64 characters long.";
    }
    bool hasLetter = false;
    bool hasDigit = false;
    for (size_t i = 0; i < password.size(); i++) {
        char c = password[i];
        if ((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z')) hasLetter = true;
        if (c >= '0' && c <= '9') hasDigit = true;
        if (c == ' ' || c == '|') {
            return "Password cannot contain spaces or the | character.";
        }
    }
    if (!hasLetter || !hasDigit) {
        return "Password needs at least one letter and one digit.";
    }
    if (!username.empty() && toLowerCase(password).find(toLowerCase(username)) != string::npos) {
        return "Password cannot contain your username.";
    }
    return "";
}

// A 4-digit PIN has only 10,000 possible values, so hashing alone cannot
// protect it. What protects it is the lock after 3 wrong tries (auth.cpp),
// plus refusing the PINs people guess first.
string checkPinRules(const string& pin) {
    if (pin.size() != 4 || !isDigitsOnly(pin)) {
        return "The PIN must be exactly 4 digits.";
    }
    if (pin[0] == pin[1] && pin[1] == pin[2] && pin[2] == pin[3]) {
        return "Do not use the same digit four times (like 1111).";
    }
    bool goingUp = true;
    bool goingDown = true;
    for (int i = 1; i < 4; i++) {
        if (pin[i] != pin[i - 1] + 1) goingUp = false;
        if (pin[i] != pin[i - 1] - 1) goingDown = false;
    }
    if (goingUp || goingDown) {
        return "Do not use digits in a row (like 1234 or 4321).";
    }
    return "";
}

// A one-time code (OTP) for logins and for checking a mobile number.
string makeOtp() {
#ifdef SECUREBANK_DEMO_BUILD
    // Only in the special build used by the automated demo on GitHub, so the
    // scripted keyboard input knows the code. Never defined in a normal build.
    return "123456";
#else
    // rand() is fine for a class project. Real codes need a cryptographic random source.
    string code = "";
    for (int i = 0; i < 6; i++) {
        code += (char)('0' + rand() % 10);
    }
    return code;
#endif
}

bool isSessionExpired(long long secondsWaited) {
    return secondsWaited > SESSION_TIMEOUT_SECONDS;
}
