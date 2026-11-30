#ifndef SECURITY_H
#define SECURITY_H

#include <string>

const int MAX_FAILED_LOGINS = 3;   // wrong passwords before an account locks
const int MAX_FAILED_PINS = 3;     // wrong transaction PINs before an account locks
const int HASH_ROUNDS = 100000;    // more rounds = slower password guessing

std::string makeSalt();
std::string hashPassword(const std::string& password, const std::string& salt);
bool passwordMatches(const std::string& password, const std::string& salt, const std::string& storedHash);

// Each returns "" when the value is fine, or a message explaining the problem.
std::string checkUsernameRules(const std::string& username);
std::string checkPasswordRules(const std::string& password, const std::string& username);
std::string checkPinRules(const std::string& pin);

#endif
