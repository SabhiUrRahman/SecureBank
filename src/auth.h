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

// Logging in has two steps for customers: the password, then a one-time code.
//
// Step 1. On success 'index' is the account and 'event' is PASSWORD_OK; the login
// is not finished yet. Otherwise 'event' is LOGIN_FAILED, ACCOUNT_LOCKED or LOGIN_WHILE_LOCKED.
std::string login(std::vector<Account>& accounts, const std::string& username,
                  const std::string& password, int& index, std::string& event);

// Step 2. Checks a typed code. Returns "" when it is right; otherwise a message,
// and otp.triesLeft becomes 0 once the code has expired or was wrong 3 times.
std::string checkOtpCode(OtpState& otp, const std::string& typed, long long now);

// A failed second step counts like a wrong password (3 in a row lock the account).
// Returns the lock message, or "" if the account is still open. 'event' is
// OTP_FAILED or ACCOUNT_LOCKED.
std::string failSecondStep(Account& account, std::string& event);

// Finishes a login: remembers when it happened and resets the wrong-try counter.
// 'previousLogin' and 'wrongTries' are what to show the customer.
void completeLogin(Account& account, std::string& previousLogin, int& wrongTries);

// "Not you?" The customer locks their own account; only an officer can open it again.
std::string blockAccountByCustomer(Account& account);

std::string changePassword(Account& account, const std::string& oldPassword,
                           const std::string& newPassword);

// Transaction PIN. checkPin counts wrong tries and locks the account after 3.
// 'event' is PIN_OK, PIN_WRONG or PIN_LOCKED.
std::string checkPin(Account& account, const std::string& pin, std::string& event);
std::string setPin(Account& account, const std::string& newPin);

// Staff roles: "officer" (front desk) and "manager" (approves what officers ask for).
bool hasRole(const std::vector<Account>& accounts, const std::string& role);
bool isStaff(const Account& account);

std::string unlockAccount(std::vector<Account>& accounts, int accountNumber);
std::string verifyCustomer(std::vector<Account>& accounts, int accountNumber);

// Device binding: an account is used on one device. Logging in on a different one
// replaces it, sets 'newDevice', and starts a 2-hour cooling-off with no money out.
void registerDevice(Account& account, const std::string& deviceId, long long now, bool& newDevice);

// Lost phone, before logging in: blocks the account when the username, CNIC and date
// of birth all match. The screen gives the same answer either way.
bool blockByDetails(std::vector<Account>& accounts, const std::string& username,
                    const std::string& cnic, const std::string& dateOfBirth, int& index);

#endif
