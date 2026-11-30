#include "auth.h"
#include "bank.h"
#include "kyc.h"
#include "security.h"
#include "utils.h"

#include <ctime>

using namespace std;

static bool registerFailure(Account& account);     // written further down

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
    a.dailyLimit = limitsFor(a.accountType).defaultDaily;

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
    a.accountNumber = nextAccountNumber(accounts, role);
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
    a.lastLogin = "";
    a.dailyLimit = 0;                    // set from the account type for customers
    a.pendingLimit = 0;
    a.pendingLimitAt = 0;
    a.deviceId = "";
    a.coolingUntil = 0;
    a.passwordChangedAt = 0;
    a.heldAmount = 0;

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
        if (registerFailure(account)) {
            event = "ACCOUNT_LOCKED";
            return "Too many wrong passwords. This account is now locked. Ask a bank officer to unlock it.";
        }
        event = "LOGIN_FAILED";
        return wrongDetails;
    }

    // An old (pre-SHA-256) hash is replaced now, while the password is known.
    // Real systems upgrade hashes the same way, one login at a time.
    if (needsRehash(account.passwordHash)) {
        account.salt = makeSalt();
        account.passwordHash = hashPassword(password, account.salt);
    }

    // The counter is reset only when the whole login (with the code) succeeds.
    index = found;
    event = "PASSWORD_OK";
    return "";
}

// One more failed try. Returns true when this try locks the account.
// Admin accounts are not locked, otherwise nobody could unlock the others;
// a real bank would protect staff accounts with a hardware token instead.
static bool registerFailure(Account& account) {
    account.failedLogins++;
    if (account.role == "customer" && account.failedLogins >= MAX_FAILED_LOGINS) {
        account.locked = true;
        return true;
    }
    return false;
}

string checkOtpCode(OtpState& otp, const string& typed, long long now) {
    if (otp.triesLeft <= 0) {
        return "This code can no longer be used. Please start again.";
    }
    if (now - otp.sentAt > OTP_VALID_SECONDS) {
        otp.triesLeft = 0;
        return "This code has expired. Please start again to get a new one.";
    }
    if (typed == otp.code) {
        otp.triesLeft = 0;                  // a code works only once
        return "";
    }
    otp.triesLeft--;
    if (otp.triesLeft == 0) {
        return "Wrong code " + to_string(MAX_OTP_TRIES) + " times. Please start again.";
    }
    return "Wrong code. " + to_string(otp.triesLeft) + (otp.triesLeft == 1 ? " try" : " tries") + " left.";
}

string failSecondStep(Account& account, string& event) {
    if (registerFailure(account)) {
        event = "ACCOUNT_LOCKED";
        return "Too many failed logins. This account is now locked. Ask a bank officer to unlock it.";
    }
    event = "OTP_FAILED";
    return "";
}

void completeLogin(Account& account, string& previousLogin, int& wrongTries) {
    previousLogin = account.lastLogin;
    wrongTries = account.failedLogins;
    account.lastLogin = currentDateTime();
    account.failedLogins = 0;
}

string blockAccountByCustomer(Account& account) {
    if (account.locked) {
        return "This account is already locked.";
    }
    account.locked = true;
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
    account.passwordChangedAt = (long long)time(0);   // used by the fraud rules
    return "";
}

string checkPin(Account& account, const string& pin, string& event) {
    if (account.locked) {
        event = "PIN_LOCKED";
        return "This account is locked. Ask a bank officer to unlock it.";
    }
    if (passwordMatches(pin, account.pinSalt, account.pinHash)) {
        account.failedPins = 0;
        if (needsRehash(account.pinHash)) {           // upgrade an old PIN hash
            account.pinSalt = makeSalt();
            account.pinHash = hashPassword(pin, account.pinSalt);
        }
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

bool hasRole(const vector<Account>& accounts, const string& role) {
    for (size_t i = 0; i < accounts.size(); i++) {
        if (accounts[i].role == role) {
            return true;
        }
    }
    return false;
}

bool isStaff(const Account& account) {
    return account.role != "customer";
}

void registerDevice(Account& account, const string& deviceId, long long now, bool& newDevice) {
    newDevice = false;
    if (account.deviceId == deviceId) {
        return;
    }
    if (account.deviceId != "") {
        // Not the first device: a phone change is a classic first step of account
        // takeover, so money out waits 2 hours (SBP asks banks for the same).
        account.coolingUntil = now + DEVICE_COOLING_SECONDS;
        newDevice = true;
    }
    account.deviceId = deviceId;
}

bool blockByDetails(vector<Account>& accounts, const string& username,
                    const string& cnic, const string& dateOfBirth, int& index) {
    index = -1;
    int found = findAccountByUsername(accounts, username);
    if (found == -1 || accounts[found].role != "customer") {
        return false;
    }
    string cleanCnic = "";
    string cleanDate = "";
    if (checkCnic(cnic, cleanCnic) != "" || !tidyDate(dateOfBirth, cleanDate)) {
        return false;
    }
    Account& a = accounts[found];
    if (a.cnic != cleanCnic || a.dateOfBirth != cleanDate) {
        return false;
    }
    a.locked = true;
    index = found;
    return true;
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
