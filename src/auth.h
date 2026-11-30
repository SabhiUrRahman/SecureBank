#ifndef AUTH_H
#define AUTH_H

#include <string>
#include <vector>
#include "types.h"

// Each returns "" on success, or a message for the user.
std::string createAccount(std::vector<Account>& accounts, const std::string& username,
                          const std::string& fullName, const std::string& password,
                          const std::string& role, int& newIndex);

// On success 'index' is the logged-in account. On failure 'event' says what to log:
// LOGIN_FAILED, ACCOUNT_LOCKED or LOGIN_WHILE_LOCKED.
std::string login(std::vector<Account>& accounts, const std::string& username,
                  const std::string& password, int& index, std::string& event);

std::string changePassword(Account& account, const std::string& oldPassword,
                           const std::string& newPassword);

bool adminExists(const std::vector<Account>& accounts);
std::string unlockAccount(std::vector<Account>& accounts, int accountNumber);

#endif
