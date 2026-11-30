#ifndef AUTH_H
#define AUTH_H

#include <string>
#include <vector>
#include "types.h"

// Each function returns "" on success, or a message for the user.

// Customers need every field of the form; the admin needs only name, username and password.
// A new customer starts with verified = false until a bank officer checks the CNIC.
std::string createAccount(std::vector<Account>& accounts, const AccountForm& form,
                          const std::string& role, int& newIndex);

// On success 'index' is the logged-in account. 'event' says what to log:
// LOGIN_OK, LOGIN_FAILED, ACCOUNT_LOCKED or LOGIN_WHILE_LOCKED.
std::string login(std::vector<Account>& accounts, const std::string& username,
                  const std::string& password, int& index, std::string& event);

std::string changePassword(Account& account, const std::string& oldPassword,
                           const std::string& newPassword);

// Transaction PIN. checkPin counts wrong tries and locks the account after 3.
// 'event' is PIN_OK, PIN_WRONG or PIN_LOCKED.
std::string checkPin(Account& account, const std::string& pin, std::string& event);
std::string setPin(Account& account, const std::string& newPin);

bool adminExists(const std::vector<Account>& accounts);
std::string unlockAccount(std::vector<Account>& accounts, int accountNumber);
std::string verifyCustomer(std::vector<Account>& accounts, int accountNumber);

#endif
