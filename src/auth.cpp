#include "auth.h"
#include "bank.h"
#include "kyc.h"
#include "security.h"
#include "utils.h"

using namespace std;

// Checks the extra details only customers give, and copies them into the account.
static string fillCustomerDetails(const vector<Account>& accounts, const AccountForm& form, Account& a) {
    string clean = "";

    string problem = checkCnic(form.cnic, clean);
    if (problem != "") return problem;
    if (findAccountByCnic(accounts, clean) != -1) {
        return "An account with this CNIC already exists.";
    }
    a.cnic = clean;

    problem = checkDateOfBirth(form.dateOfBirth, clean);
    if (problem != "") return problem;
    a.dateOfBirth = clean;

    problem = checkMobile(form.mobile, clean);
    if (problem != "") return problem;
    a.mobile = clean;

    if (!isValidAccountType(form.accountType)) {
        return "Please choose an Asaan account or a Current account.";
    }
    a.accountType = form.accountType;

    problem = checkPinRules(form.pin);
    if (problem != "") return problem;
    a.pinSalt = makeSalt();
    a.pinHash = hashPassword(form.pin, a.pinSalt);

    a.verified = false;                  // a bank officer checks the CNIC first
    return "";
}

string createAccount(vector<Account>& accounts, const AccountForm& form,
                     const string& role, int& newIndex) {
    string problem = checkUsernameRules(form.username);
    if (problem != "") return problem;
    if (findAccountByUsername(accounts, form.username) != -1) {
        return "This username is already taken.";
    }
    if (form.fullName.size() < 3 || !isSafeText(form.fullName, 40)) {
        return "Full name must be 3 to 40 normal characters (no | sign).";
    }
    problem = checkPasswordRules(form.password, form.username);
    if (problem != "") return problem;

    Account a;
    a.accountNumber = nextAccountNumber(accounts);
    a.username = form.username;
    a.fullName = form.fullName;
    a.salt = makeSalt();
    a.passwordHash = hashPassword(form.password, a.salt);
    a.role = role;
    a.failedLogins = 0;
    a.locked = false;
    a.balance = 0;
    a.createdAt = currentDateTime();
    a.cnic = "";
    a.dateOfBirth = "";
    a.mobile = "";
    a.accountType = "";
    a.pinSalt = "";
    a.pinHash = "";
    a.failedPins = 0;
    a.verified = true;                   // staff accounts need no identity check here

    if (role == "customer") {
        problem = fillCustomerDetails(accounts, form, a);
        if (problem != "") return problem;
    }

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
        return "This account is locked to keep your money safe. Ask a bank officer to unlock it.";
    }

    if (!passwordMatches(password, account.salt, account.passwordHash)) {
        account.failedLogins++;
        // Admin accounts are not locked, otherwise nobody could unlock the others.
        // A real bank would protect admins with a second factor (OTP) instead.
        if (account.role == "customer" && account.failedLogins >= MAX_FAILED_LOGINS) {
            account.locked = true;
            event = "ACCOUNT_LOCKED";
            return "Too many wrong passwords. This account is now locked. Ask a bank officer to unlock it.";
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

string checkPin(Account& account, const string& pin, string& event) {
    if (account.locked) {
        event = "PIN_LOCKED";
        return "This account is locked. Ask a bank officer to unlock it.";
    }
    if (passwordMatches(pin, account.pinSalt, account.pinHash)) {
        account.failedPins = 0;
        event = "PIN_OK";
        return "";
    }
    account.failedPins++;
    if (account.failedPins >= MAX_FAILED_PINS) {
        account.locked = true;
        event = "PIN_LOCKED";
        return "3 wrong PINs. Your account is now locked to keep your money safe. Ask a bank officer to unlock it.";
    }
    event = "PIN_WRONG";
    int left = MAX_FAILED_PINS - account.failedPins;
    return "Wrong PIN. " + to_string(left) + (left == 1 ? " try" : " tries") + " left before the account locks.";
}

string setPin(Account& account, const string& newPin) {
    string problem = checkPinRules(newPin);
    if (problem != "") return problem;
    account.pinSalt = makeSalt();
    account.pinHash = hashPassword(newPin, account.pinSalt);
    account.failedPins = 0;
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
    accounts[index].failedPins = 0;
    return "";
}

string verifyCustomer(vector<Account>& accounts, int accountNumber) {
    int index = findAccountByNumber(accounts, accountNumber);
    if (index == -1) return "Account not found.";
    if (accounts[index].role != "customer") return "Only customers need an identity check.";
    if (accounts[index].verified) return "This customer is already verified.";
    accounts[index].verified = true;
    return "";
}
