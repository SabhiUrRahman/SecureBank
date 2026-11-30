#include "auth.h"
#include "bank.h"
#include "security.h"
#include "utils.h"

using namespace std;

string createAccount(vector<Account>& accounts, const string& username,
                     const string& fullName, const string& password,
                     const string& role, int& newIndex) {
    string problem = checkUsernameRules(username);
    if (problem != "") return problem;

    if (findAccountByUsername(accounts, username) != -1) {
        return "This username is already taken.";
    }
    if (fullName.size() < 3 || !isSafeText(fullName, 40)) {
        return "Full name must be 3 to 40 normal characters (no | sign).";
    }

    problem = checkPasswordRules(password, username);
    if (problem != "") return problem;

    Account a;
    a.accountNumber = nextAccountNumber(accounts);
    a.username = username;
    a.fullName = fullName;
    a.salt = makeSalt();
    a.passwordHash = hashPassword(password, a.salt);
    a.role = role;
    a.failedLogins = 0;
    a.locked = false;
    a.balance = 0;
    a.createdAt = currentDateTime();

    accounts.push_back(a);
    newIndex = (int)accounts.size() - 1;
    return "";
}

string login(vector<Account>& accounts, const string& username,
             const string& password, int& index, string& event) {
    const string wrongDetails = "Wrong username or password.";
    index = -1;

    int found = findAccountByUsername(accounts, username);
    if (found == -1) {
        // Hash anyway, so a wrong username takes as long as a wrong password.
        // Otherwise an attacker could time the answer to learn which usernames exist.
        hashPassword(password, "0000000000000000");
        event = "LOGIN_FAILED";
        return wrongDetails;            // same message: do not reveal that the user does not exist
    }

    Account& account = accounts[found];
    if (account.locked) {
        event = "LOGIN_WHILE_LOCKED";
        return "This account is locked after too many wrong passwords. Ask the bank admin to unlock it.";
    }

    if (!passwordMatches(password, account.salt, account.passwordHash)) {
        account.failedLogins++;
        // Admin accounts are not locked, otherwise nobody could unlock the others.
        // A real bank would protect admins with a second factor (OTP) instead.
        if (account.role == "customer" && account.failedLogins >= MAX_FAILED_LOGINS) {
            account.locked = true;
            event = "ACCOUNT_LOCKED";
            return "Too many wrong passwords. This account is now locked. Ask the bank admin to unlock it.";
        }
        event = "LOGIN_FAILED";
        return wrongDetails;
    }

    account.failedLogins = 0;
    index = found;
    event = "LOGIN_OK";
    return "";
}

string changePassword(Account& account, const string& oldPassword, const string& newPassword) {
    if (!passwordMatches(oldPassword, account.salt, account.passwordHash)) {
        return "Your current password is not correct.";
    }
    if (oldPassword == newPassword) {
        return "New password must be different from the current one.";
    }
    string problem = checkPasswordRules(newPassword, account.username);
    if (problem != "") return problem;

    account.salt = makeSalt();          // fresh salt with every new password
    account.passwordHash = hashPassword(newPassword, account.salt);
    return "";
}

bool adminExists(const vector<Account>& accounts) {
    for (size_t i = 0; i < accounts.size(); i++) {
        if (accounts[i].role == "admin") {
            return true;
        }
    }
    return false;
}

string unlockAccount(vector<Account>& accounts, int accountNumber) {
    int index = findAccountByNumber(accounts, accountNumber);
    if (index == -1) return "Account not found.";
    if (!accounts[index].locked) return "This account is not locked.";
    accounts[index].locked = false;
    accounts[index].failedLogins = 0;
    return "";
}
