#ifndef SECURITY_H
#define SECURITY_H

#include <string>

const int MAX_FAILED_LOGINS = 3;   // wrong passwords before an account locks
const int MAX_FAILED_PINS = 3;     // wrong transaction PINs before an account locks
const int OTP_VALID_SECONDS = 120; // a one-time code works for 2 minutes
const int MAX_OTP_TRIES = 3;       // wrong codes before the login has to start again
const int SESSION_TIMEOUT_SECONDS = 300;  // log out after 5 minutes without an answer
const long long DEVICE_COOLING_SECONDS = 2 * 60 * 60;  // no money out for 2 hours after a new device

std::string makeOtp();                    // 6 random digits
bool isSessionExpired(long long secondsWaited);

const int HASH_ROUNDS = 5000;      // SHA-256 rounds per password: more rounds = slower guessing
const int LEGACY_HASH_ROUNDS = 100000;

std::string makeSalt();
// "sha256$" + 64 hex characters: salted SHA-256, repeated HASH_ROUNDS times.
std::string hashPassword(const std::string& password, const std::string& salt);
bool passwordMatches(const std::string& password, const std::string& salt, const std::string& storedHash);
// Hashes from before phase 6 (FNV-1a) still work once, and are replaced at the next login.
bool needsRehash(const std::string& storedHash);
std::string legacyHash(const std::string& password, const std::string& salt);

// Each returns "" when the value is fine, or a message explaining the problem.
std::string checkUsernameRules(const std::string& username);
std::string checkPasswordRules(const std::string& password, const std::string& username);
std::string checkPinRules(const std::string& pin);

#endif
