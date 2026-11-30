#include "screens.h"
#include "config.h"
#include "ui.h"
#include "utils.h"
#include "kyc.h"
#include "security.h"
#include "storage.h"
#include "bank.h"
#include "auth.h"
#include "receipt.h"
#include "payees.h"
#include "alerts.h"
#include "fraud.h"
#include "review.h"
#include "complaints.h"
#include "statement.h"

#include <iostream>
#include <iomanip>
#include <string>
#include <vector>
#include <ctime>

using namespace std;

// Some screens open other screens, so they are declared here first.
static void openAccountAndStart(BankData& bank);
static void customerMenu(BankData& bank, int index);
static void officerMenu(BankData& bank, int index);
static void managerMenu(BankData& bank, int index);
static void cashFlow(BankData& bank, int index, bool isDeposit);

// Set when a session ends in the middle of a task (for example the user walked
// away at the PIN question), so the menu knows to log out.
static bool sessionOver = false;

// The device (phone) this copy of the program is running on. See "Switch to another phone".
static string currentDevice = "";

// =====================================================================
// Small helpers shared by many screens
// =====================================================================

static void saveOrWarn(const BankData& bank) {
    if (!saveBank(bank)) {
        showError("The data files could not be saved.");
    }
}

// Saves an alert (the customer's "SMS"). When that customer is the one using the
// program right now ('tellNow'), a short line says the alert was sent.
static void alertCustomer(BankData& bank, int accountNumber, const string& message, bool tellNow) {
    addAlert(bank.alerts, accountNumber, message);
    saveOrWarn(bank);
    int index = findAccountByNumber(bank.accounts, accountNumber);
    if (tellNow && index != -1 && bank.accounts[index].mobile != "") {
        showInfo("Alert sent to your mobile " + maskDigits(bank.accounts[index].mobile, 4) + ".");
    }
}

static const string NOT_YOU = " Not you? Block your account at once.";

// Someone who leaves an open session for too long is logged out, like a bank app does.
static bool sessionTimedOut(const BankData& bank, int index) {
    if (!isSessionExpired(secondsLastAnswerTook())) {
        return false;
    }
    logActivity("SESSION_TIMEOUT", bank.accounts[index].username);
    showError("You were away for more than " + to_string(SESSION_TIMEOUT_SECONDS / 60) +
              " minutes, so you have been logged out to keep your account safe.");
    return true;
}

// Sends a one-time code to a mobile number and asks for it.
// Returns "ok", "cancelled" or "failed" (expired, or wrong 3 times).
static string otpCheck(const string& mobile, const string& what, const string& username) {
    OtpState otp;
    otp.code = makeOtp();
    otp.sentAt = (long long)time(0);
    otp.triesLeft = MAX_OTP_TRIES;
    showSms(mobile, BANK_NAME + ": your " + what + " is " + otp.code +
                    ". It expires in 2 minutes. Never share it with anyone, not even bank staff.");
    logActivity("OTP_SENT", username);       // the code itself is never logged

    while (true) {
        string typed = readLine("Enter the 6-digit code from the SMS (0 to cancel): ");
        if (typed == "0") {
            return "cancelled";
        }
        string problem = checkOtpCode(otp, typed, (long long)time(0));
        if (problem == "") {
            logActivity("OTP_OK", username);
            return "ok";
        }
        showError(problem);
        if (otp.triesLeft == 0) {
            logActivity("OTP_WRONG_OR_EXPIRED", username);
            return "failed";
        }
    }
}

// Asks for a full name until it is usable. Returns "" if the user types 0.
static string askFullName(const string& prompt) {
    while (true) {
        string name = readLine(prompt);
        if (name == "0") {
            return "";
        }
        if (name.size() >= 3 && isSafeText(name, 40)) {
            return name;
        }
        showError("Please enter 3 to 40 normal characters (no | sign).");
    }
}

// Asks for a username that follows the rules and nobody else has. "" means cancelled.
static string askFreeUsername(const BankData& bank, const string& prompt) {
    while (true) {
        string username = readLine(prompt);
        if (username == "0") {
            return "";
        }
        string problem = checkUsernameRules(username);
        if (problem == "" && findAccountByUsername(bank.accounts, username) != -1) {
            problem = "This username is already taken. Try another one.";
        }
        if (problem == "") {
            return username;
        }
        showError(problem);
    }
}

// Asks for one personal detail until it passes its check. 'kind' is "cnic",
// "dob" or "mobile". Returns the tidy value, or "" if the user types 0.
static string askDetail(const BankData& bank, const string& prompt, const string& kind) {
    while (true) {
        string text = readLine(prompt);
        if (text == "0") {
            return "";
        }
        string clean = "";
        string problem = "";
        if (kind == "cnic") {
            problem = checkCnic(text, clean);
            if (problem == "" && findAccountByCnic(bank.accounts, clean) != -1) {
                problem = "An account with this CNIC already exists. Log in instead, "
                          "or visit a branch if you forgot your details.";
            }
        } else if (kind == "dob") {
            problem = checkDateOfBirth(text, clean);
        } else {
            problem = checkMobile(text, clean);
        }
        if (problem == "") {
            return clean;
        }
        showError(problem);
    }
}

static string limitsText(const string& accountType) {
    Limits limits = limitsFor(accountType);
    return "withdraw up to " + formatMoney(limits.maxWithdraw) + ", send up to " +
           formatMoney(limits.maxTransfer) + " at a time";
}

// Money only leaves an account after the owner types the 4-digit transaction PIN.
// 3 wrong PINs in a row lock the account.
static bool confirmWithPin(BankData& bank, int index) {
    Account& me = bank.accounts[index];
    if (me.pinHash == "") {
        // Accounts opened before PINs existed set one the first time they need it.
        showInfo("You have not set a transaction PIN yet. Please set one now.");
        setPin(me, askNewPin());
        saveOrWarn(bank);
        logActivity("PIN_SET", me.username);
    }
    string pin = readPassword("Transaction PIN: ");
    if (sessionTimedOut(bank, index)) {
        sessionOver = true;              // nothing moves, and the menu logs out
        return false;
    }
    string event = "";
    string problem = checkPin(me, pin, event);
    saveOrWarn(bank);                    // wrong-PIN counts are saved too
    if (problem == "") {
        return true;
    }
    logActivity(event, me.username);
    showError(problem);
    showInfo("Nothing was taken from your account.");
    if (event == "PIN_LOCKED") {
        alertCustomer(bank, me.accountNumber,
                      "Your account was locked after 3 wrong PINs. Visit a branch officer to unlock it.", false);
    }
    return false;
}

// Money in works at once; money out waits for the identity check, and for the
// 2-hour cooling-off after a new device. Says so before asking for anything.
static bool moneyOutAllowed(const BankData& bank, int index) {
    const Account& me = bank.accounts[index];
    if (!me.verified) {
        showError("Withdrawals and transfers open after a bank officer verifies your CNIC.");
        showInfo("You can already deposit money and receive transfers.");
        return false;
    }
    if ((long long)time(0) < me.coolingUntil) {
        showError("A new device was added to this account, so for your safety no money can leave it until " +
                  formatTime(me.coolingUntil) + ".");
        showInfo("You can still deposit money, check your account and read your alerts.");
        return false;
    }
    return true;
}

// After every deposit, withdrawal or transfer: save, log, and give a receipt.
static void finishTransaction(BankData& bank, int index, const Transaction& made, const string& event) {
    saveOrWarn(bank);
    const Account& me = bank.accounts[index];
    logActivity(event + " receipt=" + padNumber(made.id, 6), me.username);

    string receipt = buildReceipt(me, made);
    string fileName = receiptFileName(made.id);
    cout << "\n" << receipt;
    if (saveReceipt(fileName, receipt)) {
        showInfo("Receipt saved: " + fileName);
    } else {
        showError("The receipt file could not be saved.");
    }

    // An alert for every transaction, like the SMS banks must send.
    string what = "";
    if (made.type == "DEPOSIT") what = formatMoney(made.amount) + " deposited.";
    else if (made.type == "WITHDRAW") what = formatMoney(made.amount) + " withdrawn.";
    else what = formatMoney(made.amount) + " sent to " + maskAccount(made.otherAccount) + ".";
    string message = what + " Balance " + formatMoney(made.balanceAfter) + ". Receipt " + padNumber(made.id, 6) + ".";
    if (made.type != "DEPOSIT") {
        message += NOT_YOU;
    }
    alertCustomer(bank, me.accountNumber, message, true);

    if (made.type == "TRANSFER_OUT") {
        int toIndex = findAccountByNumber(bank.accounts, made.otherAccount);
        alertCustomer(bank, made.otherAccount,
                      formatMoney(made.amount) + " received from " + maskAccount(me.accountNumber) +
                      ". Balance " + formatMoney(bank.accounts[toIndex].balance) + ".", false);
    }
}

static void offerDeposit(BankData& bank, int index) {
    if (askYesNo("Deposit money now?")) {
        cashFlow(bank, index, true);
    }
}

// =====================================================================
// Opening an account and logging in
// =====================================================================

static int cancelOpening() {
    showInfo("Cancelled. No account was opened.");
    return -1;
}

// Step 5: returns "asaan", "current", or "" when cancelled.
static string askAccountType() {
    int choice = showMenu("Step 5 of 7 - Account type",
                          {"Asaan account: everyday use, " + limitsText("asaan"),
                           "Current account: higher limits, " + limitsText("current"),
                           "Cancel"});
    if (choice == 1) return "asaan";
    if (choice == 2) return "current";
    return "";
}

// Returns the index of the new account, or -1 if the user cancelled.
static int openAccountFlow(BankData& bank) {
    printTitle("Open a new account");
    showInfo("7 short steps, like opening an account at a branch.");
    showInfo("This is a simulation: use made-up details only. CNIC numbers must start with " +
             DEMO_CNIC_PREFIX + ".");
    showInfo("Type 0 at any step to cancel.\n");

    AccountForm form;
    form.fullName = askFullName("Step 1 of 7 - Your full name: ");
    if (form.fullName == "") return cancelOpening();

    form.cnic = askDetail(bank, "Step 2 of 7 - CNIC number (like 00000-1234567-1): ", "cnic");
    if (form.cnic == "") return cancelOpening();

    form.dateOfBirth = askDetail(bank, "Step 3 of 7 - Date of birth (DD-MM-YYYY): ", "dob");
    if (form.dateOfBirth == "") return cancelOpening();

    // Like a real bank, make sure the mobile number belongs to this person.
    while (true) {
        form.mobile = askDetail(bank, "Step 4 of 7 - Mobile number (like 0300-1234567): ", "mobile");
        if (form.mobile == "") return cancelOpening();
        string result = otpCheck(form.mobile, "code to confirm this mobile number", "-");
        if (result == "ok") {
            showInfo("Mobile number confirmed.\n");
            break;
        }
        if (result == "cancelled") return cancelOpening();
        showInfo("Let's try again. You can type the same number or a different one.");
    }

    form.accountType = askAccountType();
    if (form.accountType == "") return cancelOpening();

    form.username = askFreeUsername(bank, "Step 6 of 7 - Choose a username (4-20 letters, digits or _): ");
    if (form.username == "") return cancelOpening();
    showInfo("Now choose a password: at least 8 characters, with a letter and a digit.");
    form.password = askNewPassword(form.username);

    showInfo("Step 7 of 7 - Transaction PIN: 4 digits you type before money leaves your account.");
    form.pin = askNewPin();

    printTitle("Please check your details");
    showInfo("Full name     : " + form.fullName);
    showInfo("CNIC          : " + form.cnic);
    showInfo("Date of birth : " + form.dateOfBirth);
    showInfo("Mobile        : " + form.mobile);
    showInfo("Account type  : " + accountTypeLabel(form.accountType));
    showInfo("Username      : " + form.username);
    if (!askYesNo("Are these details correct?")) {
        showInfo("Nothing was saved. Choose 'Open a new account' again to start over.");
        return -1;
    }

    printTitle("Terms (short version)");
    showInfo("1. " + DEMO_NOTICE);
    showInfo("2. Keep your password and PIN secret. The bank will never ask for them.");
    showInfo("3. Deposits work right away. Withdrawals and transfers open after a bank officer");
    showInfo("   checks your CNIC.");
    showInfo("4. 3 wrong passwords or 3 wrong PINs lock the account until an officer unlocks it.");
    if (!askYesNo("Do you agree to these terms?")) {
        return cancelOpening();
    }

    int index = -1;
    string problem = createAccount(bank.accounts, form, "customer", index);
    if (problem != "") {
        showError(problem);
        return -1;
    }
    saveOrWarn(bank);
    logActivity("ACCOUNT_CREATED", form.username);

    const Account& me = bank.accounts[index];
    printTitle("Welcome to " + BANK_NAME);
    showInfo("Your account is open. Your account number is " + to_string(me.accountNumber) + ".");
    showInfo("IBAN           : " + formatIban(makeIban(me.accountNumber)));
    showInfo("Account type   : " + accountTypeLabel(me.accountType));
    showInfo("Identity check : pending");
    showInfo("Daily limit    : " + formatMoney(me.dailyLimit) + " (you can lower it any time)");
    showInfo("\nYou can deposit money now. Withdrawals and transfers open after a bank officer");
    showInfo("checks your CNIC. Share your account number or IBAN to receive money;");
    showInfo("never share your password or PIN.");
    addAlert(bank.alerts, me.accountNumber, "Welcome to " + BANK_NAME + ". Your account " +
             maskAccount(me.accountNumber) + " is open. Identity check: pending.");
    saveOrWarn(bank);
    return index;
}

// A new customer goes straight from opening the account to using it.
static void openAccountAndStart(BankData& bank) {
    int index = openAccountFlow(bank);
    if (index == -1) {
        return;
    }
    string previous = "";
    int wrongTries = 0;
    completeLogin(bank.accounts[index], previous, wrongTries);   // this is the first login
    bool newDevice = false;
    registerDevice(bank.accounts[index], currentDevice, (long long)time(0), newDevice);   // the first device
    saveOrWarn(bank);
    logActivity("LOGIN_OK new account", bank.accounts[index].username);
    showInfo("\nYou are now logged in. Your balance is Rs 0.00.");
    if (askYesNo("Make your first deposit now?")) {
        cashFlow(bank, index, true);
    }
    customerMenu(bank, index);
}

// Shown right after a login, so people notice if someone else used their account.
static void showLoginSummary(const Account& me, const string& previousLogin, int wrongTries) {
    printTitle("Welcome back, " + me.fullName);
    if (previousLogin == "") {
        showInfo("This is your first login.");
    } else {
        showInfo("Your last login: " + previousLogin);
    }
    if (wrongTries > 0) {
        showError(to_string(wrongTries) + (wrongTries == 1 ? " failed login attempt" : " failed login attempts") +
                  " since your last login.");
        showInfo("If that was not you, change your password, or block your account in 'Settings and security'.");
    } else if (me.role == "customer") {
        showInfo("Not you last time? Block your account in 'Settings and security'.");
    }
}

// Step 2 of a customer login. Returns true when the code was right.
static bool secondStep(BankData& bank, int index) {
    Account& me = bank.accounts[index];
    if (me.mobile == "") {
        // Only accounts from the first version have no mobile number.
        showError("No mobile number on file, so no code can be sent. Please ask a bank officer to add one.");
        logActivity("OTP_SKIPPED_NO_MOBILE", me.username);
        return true;
    }
    showInfo("Password correct. We sent a one-time code to your mobile number.");
    string result = otpCheck(me.mobile, "login code", me.username);
    if (result == "ok") {
        return true;
    }
    // A cancelled or failed code counts like a wrong password, so someone who knows
    // the password but not the phone cannot keep trying for free.
    showInfo("Login stopped. Nothing was changed.");
    string event = "";
    string lockMessage = failSecondStep(me, event);
    saveOrWarn(bank);
    logActivity(event, me.username);
    if (lockMessage != "") {
        showError(lockMessage);
        alertCustomer(bank, me.accountNumber,
                      "Your account was locked after 3 failed logins. Visit a branch officer to unlock it.", false);
    }
    return false;
}

static void loginFlow(BankData& bank) {
    while (true) {
        printTitle("Log in");
        string username = readLine("Username: ");
        string password = readPassword("Password: ");

        int index = -1;
        string event = "";
        string problem = login(bank.accounts, username, password, index, event);
        saveOrWarn(bank);                    // wrong-password counts are saved too
        logActivity(event, username);

        if (problem == "") {
            Account& me = bank.accounts[index];
            if (me.role == "customer" && !secondStep(bank, index)) {
                return;
            }
            string previous = "";
            int wrongTries = 0;
            completeLogin(me, previous, wrongTries);
            saveOrWarn(bank);
            logActivity("LOGIN_OK", me.username);
            showLoginSummary(me, previous, wrongTries);
            if (me.role == "customer") {
                alertCustomer(bank, me.accountNumber, "Login to your account at " + me.lastLogin + "." + NOT_YOU, false);

                // Device binding: a login on a different phone starts a 2-hour cooling-off.
                bool newDevice = false;
                registerDevice(me, currentDevice, (long long)time(0), newDevice);
                saveOrWarn(bank);
                if (newDevice) {
                    logActivity("NEW_DEVICE " + currentDevice, me.username);
                    showError("New device: this is the first login on this phone.");
                    showInfo("For your safety, no money can leave your account until " + formatTime(me.coolingUntil) + ".");
                    alertCustomer(bank, me.accountNumber, "A new device was added to your account. No money can leave "
                                  "it until " + formatTime(me.coolingUntil) + "." + NOT_YOU, false);
                }
            }

            if (me.role == "officer") {
                officerMenu(bank, index);
            } else if (me.role == "manager") {
                managerMenu(bank, index);
            } else {
                customerMenu(bank, index);
            }
            return;
        }

        showError(problem);
        if (event == "ACCOUNT_LOCKED") {
            int locked = findAccountByUsername(bank.accounts, username);
            alertCustomer(bank, bank.accounts[locked].accountNumber,
                          "Your account was locked after 3 wrong passwords. Visit a branch officer to unlock it.", false);
        }
        if (event == "ACCOUNT_LOCKED" || event == "LOGIN_WHILE_LOCKED") {
            return;                          // only a bank officer can help now
        }

        // We never say whether the username exists (that would help attackers
        // collect usernames), but we still guide people who have no account yet.
        int next = showMenu("What would you like to do?",
                            {"Try again", "I don't have an account yet: open one", "Back to main menu"});
        if (next == 1) {
            continue;
        }
        if (next == 2) {
            openAccountAndStart(bank);
        }
        return;
    }
}

// =====================================================================
// Customer screens
// =====================================================================

// Deposit and withdrawal follow the same steps, so one function does both.
static void cashFlow(BankData& bank, int index, bool isDeposit) {
    printTitle(isDeposit ? "Deposit (cash at branch or ATM)" : "Withdraw");
    const Account& me = bank.accounts[index];

    if (!isDeposit) {
        if (!moneyOutAllowed(bank, index)) {
            return;
        }
        if (me.balance == 0) {
            showError("Your balance is Rs 0.00, so there is nothing to withdraw.");
            offerDeposit(bank, index);
            return;
        }
    }
    Limits limits = limitsFor(me.accountType);
    showInfo("Balance: " + formatMoney(me.balance));
    if (isDeposit) {
        showInfo("Limit per deposit: " + formatMoney(limits.maxDeposit));
    } else {
        showInfo("Limit per withdrawal: " + formatMoney(limits.maxWithdraw) +
                 "  |  Left today: " + formatMoney(dailyLeft(bank.accounts, bank.transactions, index)));
    }
    string prompt = isDeposit ? "Amount to deposit (Rs, 0 to cancel): "
                              : "Amount to withdraw (Rs, 0 to cancel): ";

    Paisa amount = 0;
    while (true) {
        if (!askAmount(prompt, amount)) {
            showInfo("Cancelled. Nothing changed.");
            return;
        }
        string problem = isDeposit ? checkDeposit(bank.accounts, index, amount)
                                   : checkWithdraw(bank.accounts, bank.transactions, index, amount);
        if (problem == "") {
            break;
        }
        showError(problem);                  // over the limit or not enough money: ask again
    }

    if (!isDeposit && !confirmWithPin(bank, index)) {
        return;
    }

    Transaction made;
    string problem = isDeposit ? deposit(bank.accounts, bank.transactions, index, amount, made)
                               : withdraw(bank.accounts, bank.transactions, index, amount, made);
    if (problem != "") {
        showError(problem);
        return;
    }
    finishTransaction(bank, index, made, isDeposit ? "DEPOSIT" : "WITHDRAW");
}

// "Sara (S*** M****, **0003)"
static string payeeLabel(const BankData& bank, const Beneficiary& payee) {
    int index = findAccountByNumber(bank.accounts, payee.payeeAccount);
    string name = (index == -1) ? "closed account" : maskName(bank.accounts[index].fullName);
    return payee.nickname + " (" + name + ", " + maskAccount(payee.payeeAccount) + ")";
}

// Saves a new payee after checking the account, the name and a one-time code.
// Returns the payee's account number, or 0 if nothing was saved.
static int addPayeeFlow(BankData& bank, int index) {
    printTitle("Add a payee");
    showInfo("Money can only be sent to saved payees. Saving one needs a one-time code.");
    Account& me = bank.accounts[index];

    int payeeNumber = 0;
    while (true) {
        if (!askNumber("Payee account number (0 to cancel): ", payeeNumber)) {
            showInfo("Cancelled. No payee was saved.");
            return 0;
        }
        string problem = checkNewPayee(bank.accounts, bank.payees, index, payeeNumber);
        if (problem != "") {
            showError(problem);
            continue;
        }
        int payeeIndex = findAccountByNumber(bank.accounts, payeeNumber);
        showInfo("Account holder: " + maskName(bank.accounts[payeeIndex].fullName) +
                 " (" + maskAccount(payeeNumber) + ")");
        if (askYesNo("Is this the right person?")) {
            break;
        }
    }

    string nickname = "";
    while (true) {
        nickname = readLine("A nickname for this payee, like Sara or Landlord (0 to cancel): ");
        if (nickname == "0") {
            showInfo("Cancelled. No payee was saved.");
            return 0;
        }
        string problem = checkNickname(nickname);
        if (problem == "") {
            break;
        }
        showError(problem);
    }

    if (me.mobile != "" && otpCheck(me.mobile, "code to add the payee " + nickname, me.username) != "ok") {
        showInfo("No payee was saved.");
        return 0;
    }
    string problem = addPayee(bank.accounts, bank.payees, index, payeeNumber, nickname);
    if (problem != "") {
        showError(problem);
        return 0;
    }
    saveOrWarn(bank);
    logActivity("PAYEE_ADDED account=" + to_string(payeeNumber), me.username);
    showInfo("Payee saved: " + nickname + " (" + maskAccount(payeeNumber) + ").");
    alertCustomer(bank, me.accountNumber,
                  "New payee added: " + nickname + " (" + maskAccount(payeeNumber) + ")." + NOT_YOU, true);
    return payeeNumber;
}

static void removePayeeFlow(BankData& bank, int index) {
    Account& me = bank.accounts[index];
    vector<int> mine = payeesOf(bank.payees, me.accountNumber);
    if (mine.empty()) {
        showInfo("You have no saved payees.");
        return;
    }
    vector<string> options;
    for (size_t i = 0; i < mine.size(); i++) {
        options.push_back(payeeLabel(bank, bank.payees[mine[i]]));
    }
    options.push_back("Cancel");
    int choice = showMenu("Remove which payee?", options);
    if (choice == (int)options.size()) {
        return;
    }
    Beneficiary chosen = bank.payees[mine[choice - 1]];
    if (!askYesNo("Remove " + chosen.nickname + " from your payees?")) {
        showInfo("Nothing changed.");
        return;
    }
    removePayee(bank.payees, me.accountNumber, chosen.payeeAccount);
    saveOrWarn(bank);
    logActivity("PAYEE_REMOVED account=" + to_string(chosen.payeeAccount), me.username);
    showInfo("Payee removed.");
    alertCustomer(bank, me.accountNumber,
                  "Payee removed: " + chosen.nickname + " (" + maskAccount(chosen.payeeAccount) + ").", true);
}

static void payeesScreen(BankData& bank, int index) {
    while (true) {
        vector<int> mine = payeesOf(bank.payees, bank.accounts[index].accountNumber);
        printTitle("Your payees (" + to_string(mine.size()) + ")");
        if (mine.empty()) {
            showInfo("No payees yet.");
        }
        for (size_t i = 0; i < mine.size(); i++) {
            showInfo("- " + payeeLabel(bank, bank.payees[mine[i]]));
        }
        int choice = showMenu("Payees", {"Add a payee", "Remove a payee", "Back"});
        if (choice == 1) addPayeeFlow(bank, index);
        else if (choice == 2) removePayeeFlow(bank, index);
        else return;
    }
}

// Step 1 of a transfer: pick a saved payee, or add one. Returns 0 if cancelled.
static int choosePayee(BankData& bank, int index) {
    vector<int> mine = payeesOf(bank.payees, bank.accounts[index].accountNumber);
    if (mine.empty()) {
        showInfo("You have no saved payees yet. Money can only be sent to a saved payee.");
        if (!askYesNo("Add a payee now?")) {
            return 0;
        }
        return addPayeeFlow(bank, index);
    }
    vector<string> options;
    for (size_t i = 0; i < mine.size(); i++) {
        options.push_back(payeeLabel(bank, bank.payees[mine[i]]));
    }
    options.push_back("Add a new payee");
    options.push_back("Cancel");
    int choice = showMenu("Send money to", options);
    if (choice == (int)options.size()) {
        return 0;
    }
    if (choice == (int)options.size() - 1) {
        return addPayeeFlow(bank, index);
    }
    return bank.payees[mine[choice - 1]].payeeAccount;
}

static void transferFlow(BankData& bank, int index) {
    printTitle("Transfer money");
    if (!moneyOutAllowed(bank, index)) {
        return;
    }
    if (bank.accounts[index].balance == 0) {
        showError("Your balance is Rs 0.00. Deposit money before sending any.");
        offerDeposit(bank, index);
        return;
    }

    // Step 1: who gets the money? Only saved payees.
    int toNumber = choosePayee(bank, index);
    if (toNumber == 0) {
        showInfo("Cancelled. Nothing was sent.");
        return;
    }
    string payeeName = bank.payees[findPayee(bank.payees, bank.accounts[index].accountNumber, toNumber)].nickname;

    // Step 2: how much?
    printTitle("Send money to " + payeeName);
    showInfo("Balance: " + formatMoney(bank.accounts[index].balance));
    showInfo("Limit per transfer: " + formatMoney(limitsFor(bank.accounts[index].accountType).maxTransfer) +
             "  |  Left today: " + formatMoney(dailyLeft(bank.accounts, bank.transactions, index)));
    Paisa amount = 0;
    while (true) {
        if (!askAmount("Amount to send (Rs, 0 to cancel): ", amount)) {
            showInfo("Cancelled. Nothing was sent.");
            return;
        }
        string problem = checkTransfer(bank.accounts, bank.transactions, index, toNumber, amount);
        if (problem == "") {
            break;
        }
        showError(problem);
    }

    // Step 3: last checks before money leaves the account.
    if (!askYesNo("Send " + formatMoney(amount) + " to " + payeeName + " (" + maskAccount(toNumber) + ")?")) {
        showInfo("Cancelled. Nothing was sent.");
        return;
    }
    if (!confirmWithPin(bank, index)) {
        return;
    }

    // Fraud rules: a risky transfer waits until two staff members check it.
    Account& me = bank.accounts[index];
    const Beneficiary& payee = bank.payees[findPayee(bank.payees, me.accountNumber, toNumber)];
    string reason = fraudReason(me, payee, amount, (long long)time(0));
    if (reason != "") {
        int heldId = 0;
        string problem = holdTransfer(bank, index, toNumber, amount, reason, heldId);
        if (problem != "") {
            showError(problem);
            return;
        }
        saveOrWarn(bank);
        logActivity("TRANSFER_HELD hold=" + padNumber(heldId, 4), me.username);
        printTitle("Transfer on hold");
        showInfo("This transfer is on hold for a security check. Nothing has been sent yet.");
        showInfo("Reason: " + reason);
        showInfo(formatMoney(amount) + " is set aside from your balance until the bank decides.");
        showInfo("A bank officer will call you on your registered mobile number to confirm it.");
        alertCustomer(bank, me.accountNumber, "Your transfer of " + formatMoney(amount) + " to " + payeeName + " (" +
                      maskAccount(toNumber) + ") is on hold for a security check (hold " + padNumber(heldId, 4) +
                      "). The bank will call you." + NOT_YOU, true);
        return;
    }

    Transaction made;
    string problem = transfer(bank.accounts, bank.transactions, index, toNumber, amount, made);
    if (problem != "") {
        showError(problem);
        return;
    }
    finishTransaction(bank, index, made, "TRANSFER");
}

static void accountScreen(const BankData& bank, int index) {
    const Account& me = bank.accounts[index];
    Limits limits = limitsFor(me.accountType);
    printTitle("Your account");
    showInfo("Name           : " + me.fullName);
    showInfo("Account number : " + to_string(me.accountNumber));
    showInfo("IBAN           : " + formatIban(makeIban(me.accountNumber)));
    showInfo("Account type   : " + accountTypeLabel(me.accountType));
    showInfo("Identity check : " + string(me.verified ? "verified" : "pending (visit a branch officer)"));
    showInfo("Mobile         : " + maskDigits(me.mobile, 4));
    showInfo("Balance        : " + formatMoney(me.balance));
    if (me.heldAmount > 0) {
        showInfo("On hold        : " + formatMoney(me.heldAmount) + " (a transfer waiting for a security check)");
        showInfo("Available      : " + formatMoney(availableBalance(me)));
    }
    showInfo("Limits         : " + limitsText(me.accountType) + ", deposit up to " +
             formatMoney(limits.maxDeposit));
    showInfo("Daily limit    : " + formatMoney(me.dailyLimit) + ", left today " +
             formatMoney(dailyLeft(bank.accounts, bank.transactions, index)));
    showInfo("Device         : " + (me.deviceId == "" ? string("-") : me.deviceId));
    if ((long long)time(0) < me.coolingUntil) {
        showInfo("New device     : no money out until " + formatTime(me.coolingUntil));
    }
}

static void reportProblemFlow(BankData& bank, int index) {
    printTitle("Report a problem");
    int choice = showMenu("What is it about?", {complaintCategory(1), complaintCategory(2),
                                                complaintCategory(3), complaintCategory(4), "Cancel"});
    if (choice == 5) {
        return;
    }
    if (choice == 2) {
        showError("If money was taken without your permission, also block your account in");
        showError("'Settings and security' so nothing else can leave it.");
    }
    Account& me = bank.accounts[index];
    while (true) {
        string text = readLine("Describe the problem in a few words (0 to cancel): ");
        if (text == "0") {
            showInfo("Nothing was sent.");
            return;
        }
        int ticket = 0;
        string problem = fileComplaint(bank.complaints, me.accountNumber, complaintCategory(choice), text, ticket);
        if (problem == "") {
            saveOrWarn(bank);
            logActivity("COMPLAINT_FILED ticket=" + padNumber(ticket, 6), me.username);
            showInfo("Thank you. Your complaint number is " + padNumber(ticket, 6) + ".");
            showInfo("A bank officer will reply here and in your alerts.");
            alertCustomer(bank, me.accountNumber, "Complaint " + padNumber(ticket, 6) + " received: " +
                          complaintCategory(choice) + ". We will reply in the app.", true);
            return;
        }
        showError(problem);
    }
}

static void myComplaintsScreen(const BankData& bank, int index) {
    printTitle("My complaints");
    vector<int> mine = complaintsOf(bank.complaints, bank.accounts[index].accountNumber);
    if (mine.empty()) {
        showInfo("You have not reported any problems.");
        return;
    }
    for (size_t i = 0; i < mine.size(); i++) {
        const Complaint& c = bank.complaints[mine[i]];
        showInfo(padNumber(c.id, 6) + "  " + c.createdAt + "  " + c.category + "  [" + c.status + "]");
        showInfo("        You: " + c.text);
        if (c.reply != "") {
            showInfo("        Bank: " + c.reply);
        }
    }
}

static void helpMenu(BankData& bank, int index) {
    while (true) {
        int choice = showMenu("Help and complaints", {"Report a problem", "My complaints", "Back"});
        if (sessionTimedOut(bank, index)) {
            sessionOver = true;
            return;
        }
        if (choice == 1) reportProblemFlow(bank, index);
        else if (choice == 2) myComplaintsScreen(bank, index);
        else return;
    }
}

static void statementScreen(const BankData& bank, int index) {
    printTitle("Mini statement (last 10)");
    vector<Transaction> list = lastTransactions(bank.transactions, bank.accounts[index].accountNumber, 10);
    if (list.empty()) {
        showInfo("No transactions yet. Your first deposit will show up here.");
        return;
    }
    cout << left << setw(21) << "Date & Time" << setw(19) << "Type"
         << right << setw(18) << "Amount" << setw(20) << "Balance" << "\n";
    for (size_t i = 0; i < list.size(); i++) {
        string amount = formatMoney(list[i].amount);
        if (list[i].type == "WITHDRAW" || list[i].type == "TRANSFER_OUT") {
            amount = "-" + amount;
        }
        cout << left << setw(21) << list[i].dateTime << setw(19) << typeLabel(list[i].type)
             << right << setw(18) << amount << setw(20) << formatMoney(list[i].balanceAfter) << "\n";
    }
    showInfo("\nCurrent balance: " + formatMoney(bank.accounts[index].balance));
}

// A statement for any period, like the ones banks send, and saved as a file if wanted.
static void dateStatementFlow(BankData& bank, int index) {
    printTitle("Statement for dates");
    string today = currentDateTime().substr(0, 10);
    string fromDay = "";
    while (true) {
        string text = readLine("From date (DD-MM-YYYY, 0 to cancel): ");
        if (text == "0") return;
        fromDay = dayFromDate(text);
        if (fromDay != "" && fromDay <= today) break;
        showError(fromDay == "" ? "Please enter a real date as DD-MM-YYYY." : "The start date cannot be in the future.");
    }
    string toDay = "";
    while (true) {
        string text = readLine("To date (DD-MM-YYYY, press Enter for today): ");
        if (text == "0") return;
        toDay = (text == "") ? today : dayFromDate(text);
        if (toDay == "") {
            showError("Please enter a real date as DD-MM-YYYY.");
        } else if (toDay < fromDay) {
            showError("The end date must be on or after the start date.");
        } else if (toDay > today) {
            showError("The end date cannot be in the future.");
        } else {
            break;
        }
    }

    const Account& me = bank.accounts[index];
    string statement = buildStatement(me, bank.transactions, fromDay, toDay);
    cout << "\n" << statement;
    if (askYesNo("Save this statement as a file?")) {
        string fileName = statementFileName(me.accountNumber, fromDay, toDay);
        if (saveReceipt(fileName, statement)) {      // saving text to a file works the same way
            showInfo("Statement saved: " + fileName);
            logActivity("STATEMENT_SAVED", me.username);
        } else {
            showError("The statement file could not be saved.");
        }
    }
}

static void statementsMenu(BankData& bank, int index) {
    while (true) {
        int choice = showMenu("Statements", {"Mini statement (last 10)", "Statement for dates", "Back"});
        if (sessionTimedOut(bank, index)) {
            sessionOver = true;
            return;
        }
        if (choice == 1) statementScreen(bank, index);
        else if (choice == 2) dateStatementFlow(bank, index);
        else return;
    }
}

static void changePasswordFlow(BankData& bank, int index) {
    printTitle("Change password");
    Account& me = bank.accounts[index];
    string oldPassword = readPassword("Current password: ");
    if (!passwordMatches(oldPassword, me.salt, me.passwordHash)) {
        logActivity("PASSWORD_CHANGE_FAILED", me.username);
        showError("Your current password is not correct. Nothing changed.");
        return;
    }
    showInfo("Now choose your new password.");
    while (true) {
        string newPassword = askNewPassword(me.username);
        string problem = changePassword(me, oldPassword, newPassword);
        if (problem == "") {
            break;
        }
        showError(problem);                  // for example: same as the old one
    }
    saveOrWarn(bank);
    logActivity("PASSWORD_CHANGED", me.username);
    showInfo("Password changed. Use the new one next time you log in.");
    alertCustomer(bank, me.accountNumber, "Your password was changed." + NOT_YOU, true);
}

static void changePinFlow(BankData& bank, int index) {
    printTitle("Change transaction PIN");
    Account& me = bank.accounts[index];
    string oldPin = "";
    if (me.pinHash != "") {
        oldPin = readPassword("Current PIN: ");
        string event = "";
        string problem = checkPin(me, oldPin, event);   // wrong tries count here too
        saveOrWarn(bank);
        if (problem != "") {
            logActivity(event, me.username);
            showError(problem);
            return;
        }
    }
    showInfo("Now choose your new PIN.");
    while (true) {
        string newPin = askNewPin();
        if (newPin == oldPin) {
            showError("The new PIN must be different from the current one.");
            continue;
        }
        setPin(me, newPin);
        break;
    }
    saveOrWarn(bank);
    logActivity("PIN_CHANGED", me.username);
    showInfo("PIN changed.");
    alertCustomer(bank, me.accountNumber, "Your transaction PIN was changed." + NOT_YOU, true);
}

static void dailyLimitFlow(BankData& bank, int index) {
    Account& me = bank.accounts[index];
    Limits limits = limitsFor(me.accountType);
    printTitle("Daily limit");
    showInfo("The most that can leave your account in one day (withdrawals and transfers).");
    showInfo("Your daily limit : " + formatMoney(me.dailyLimit));
    showInfo("Left today       : " + formatMoney(dailyLeft(bank.accounts, bank.transactions, index)));
    showInfo("Highest allowed  : " + formatMoney(limits.maxDaily) + " (" + accountTypeLabel(me.accountType) + ")");
    if (me.pendingLimit > 0) {
        showInfo("Waiting          : " + formatMoney(me.pendingLimit) + " from " + formatTime(me.pendingLimitAt));
    }
    showInfo("Lowering works at once. Raising needs a one-time code and starts after 2 hours.");

    Paisa newLimit = 0;
    bool raise = false;
    while (true) {
        if (!askAmount("New daily limit (Rs, 0 to cancel): ", newLimit)) {
            showInfo("Nothing changed.");
            return;
        }
        if (newLimit > limits.maxDaily) {
            showError("The highest daily limit for this account is " + formatMoney(limits.maxDaily) + ".");
            continue;
        }
        if (newLimit == me.dailyLimit) {
            showError("Your daily limit is already " + formatMoney(newLimit) + ".");
            continue;
        }
        raise = (newLimit > me.dailyLimit);
        break;
    }
    if (raise && me.mobile != "" &&
        otpCheck(me.mobile, "code to raise your daily limit", me.username) != "ok") {
        showInfo("Nothing changed.");
        return;
    }

    bool raisedLater = false;
    string problem = changeDailyLimit(me, newLimit, (long long)time(0), raisedLater);
    if (problem != "") {
        showError(problem);
        return;
    }
    saveOrWarn(bank);
    if (raisedLater) {
        logActivity("DAILY_LIMIT_RAISE_REQUESTED", me.username);
        showInfo("Your daily limit will become " + formatMoney(newLimit) + " at " + formatTime(me.pendingLimitAt) +
                 ". Until then it stays " + formatMoney(me.dailyLimit) + ".");
        alertCustomer(bank, me.accountNumber, "Daily limit raise to " + formatMoney(newLimit) + " requested. It starts at " +
                      formatTime(me.pendingLimitAt) + "." + NOT_YOU, true);
    } else {
        logActivity("DAILY_LIMIT_LOWERED", me.username);
        showInfo("Done. Your daily limit is now " + formatMoney(me.dailyLimit) + ".");
        alertCustomer(bank, me.accountNumber, "Daily limit lowered to " + formatMoney(me.dailyLimit) + ".", true);
    }
}

static void alertsScreen(BankData& bank, int index) {
    int accountNumber = bank.accounts[index].accountNumber;
    vector<Alert> list = latestAlerts(bank.alerts, accountNumber, 15);
    printTitle("Alerts (latest 15)");
    if (list.empty()) {
        showInfo("No alerts yet.");
        return;
    }
    for (size_t i = 0; i < list.size(); i++) {
        string mark = list[i].read ? "  " : "* ";
        vector<string> lines = wrapText(list[i].message, 60);
        showInfo(mark + list[i].dateTime + "  " + (lines.empty() ? "" : lines[0]));
        for (size_t j = 1; j < lines.size(); j++) {
            showInfo(string(23, ' ') + lines[j]);
        }
    }
    showInfo("\n* = new");
    markAlertsRead(bank.alerts, accountNumber);
    saveOrWarn(bank);
}

// "Not you?" The customer can lock their own account at once, for example after
// losing the phone. Returns true when the account was blocked.
static bool blockFlow(BankData& bank, int index) {
    printTitle("Block my account");
    showInfo("Use this if your phone is lost, or if someone else may know your password or PIN.");
    showInfo("Nothing can be withdrawn or sent until a bank officer checks your CNIC and unblocks it.");
    if (!askYesNo("Block your account now?")) {
        showInfo("Nothing changed.");
        return false;
    }
    Account& me = bank.accounts[index];
    blockAccountByCustomer(me);
    saveOrWarn(bank);
    logActivity("BLOCKED_BY_CUSTOMER", me.username);
    showInfo("Your account is blocked. You have been logged out.");
    alertCustomer(bank, me.accountNumber,
                  "Your account is blocked as you asked. Visit a branch officer to unblock it.", true);
    return true;
}

// Password, PIN, daily limit and blocking, in one place.
// Returns true when the customer blocked the account (the session must end).
static bool settingsMenu(BankData& bank, int index) {
    while (true) {
        int choice = showMenu("Settings and security",
                              {"Daily limit", "Change password", "Change transaction PIN",
                               "Block my account (lost phone or not you)", "Back"});
        if (sessionTimedOut(bank, index)) {
            sessionOver = true;
            return false;
        }
        if (choice == 5) return false;
        if (choice == 1) dailyLimitFlow(bank, index);
        else if (choice == 2) changePasswordFlow(bank, index);
        else if (choice == 3) changePinFlow(bank, index);
        else if (choice == 4) return blockFlow(bank, index);
        if (sessionOver || bank.accounts[index].locked) return false;
    }
}

static void customerMenu(BankData& bank, int index) {
    while (true) {
        Account& me = bank.accounts[index];
        if (me.locked) {
            showInfo("You have been logged out because the account is locked.");
            return;
        }
        // A raised daily limit starts once its 2-hour wait is over.
        if (applyPendingLimit(me, (long long)time(0))) {
            saveOrWarn(bank);
            alertCustomer(bank, me.accountNumber, "Your daily limit is now " + formatMoney(me.dailyLimit) + ".", true);
        }
        string status = me.verified ? "" : "  |  identity check pending";
        if (me.heldAmount > 0) {
            status += "  |  " + formatMoney(me.heldAmount) + " on hold";
        }
        if ((long long)time(0) < me.coolingUntil) {
            status += "  |  new device: no money out until " + formatTime(me.coolingUntil);
        }
        string title = "Welcome, " + me.fullName + "  |  " + maskAccount(me.accountNumber) +
                       "  |  " + formatMoney(me.balance) + status;
        int unread = unreadAlerts(bank.alerts, me.accountNumber);
        string alertsLabel = "Alerts" + (unread > 0 ? " (" + to_string(unread) + " new)" : string(""));
        int choice = showMenu(title, {"Account details", "Deposit", "Withdraw", "Transfer money",
                                      "Payees", "Mini statement", alertsLabel, "Help and complaints",
                                      "Settings and security", "Log out"});
        if (sessionTimedOut(bank, index)) {
            return;
        }
        if (choice == 10) {
            logActivity("LOGOUT", me.username);
            showInfo("Logged out. See you soon.");
            return;
        }

        if (choice == 1) accountScreen(bank, index);
        else if (choice == 2) cashFlow(bank, index, true);
        else if (choice == 3) cashFlow(bank, index, false);
        else if (choice == 4) transferFlow(bank, index);
        else if (choice == 5) payeesScreen(bank, index);
        else if (choice == 6) statementsMenu(bank, index);
        else if (choice == 7) alertsScreen(bank, index);
        else if (choice == 8) helpMenu(bank, index);
        else if (choice == 9 && settingsMenu(bank, index)) return;

        if (sessionOver) {
            sessionOver = false;
            return;
        }
        if (bank.accounts[index].locked) {
            continue;                        // the top of the loop logs out
        }
        pressEnterToContinue();
    }
}

// =====================================================================
// Staff screens: bank officer and branch manager
// =====================================================================

static string statusOf(const Account& a) {
    if (isStaff(a)) return a.role;
    if (a.locked) return "LOCKED";
    if (!a.verified) return "pending";
    if (a.heldAmount > 0) return "verified, hold";
    return "verified";
}

static void allAccountsScreen(const BankData& bank) {
    printTitle("All accounts");
    cout << left << setw(9) << "Number" << setw(13) << "Username" << setw(18) << "Name"
         << setw(16) << "Type" << right << setw(17) << "Balance" << "  Status\n";
    for (size_t i = 0; i < bank.accounts.size(); i++) {
        const Account& a = bank.accounts[i];
        cout << left << setw(9) << a.accountNumber << setw(13) << a.username
             << setw(18) << a.fullName << setw(16) << accountTypeLabel(a.accountType)
             << right << setw(17) << formatMoney(a.balance) << "  " << statusOf(a) << "\n";
    }
}

static void verifyCustomerFlow(BankData& bank, int staffIndex) {
    printTitle("Verify a new customer (identity check)");
    bool anyPending = false;
    for (size_t i = 0; i < bank.accounts.size(); i++) {
        const Account& a = bank.accounts[i];
        if (a.role == "customer" && !a.verified) {
            showInfo(to_string(a.accountNumber) + "  " + a.fullName + "  CNIC " +
                     maskDigits(a.cnic, 4) + "  opened " + a.createdAt);
            anyPending = true;
        }
    }
    if (!anyPending) {
        showInfo("No customers are waiting for an identity check.");
        return;
    }

    int number = 0;
    int index = -1;
    while (true) {
        if (!askNumber("Account number to verify (0 to cancel): ", number)) {
            return;
        }
        index = findAccountByNumber(bank.accounts, number);
        if (index != -1 && bank.accounts[index].role == "customer" && !bank.accounts[index].verified) {
            break;
        }
        showError("That account is not waiting for an identity check.");
    }

    const Account& a = bank.accounts[index];
    printTitle("Customer details");
    showInfo("Name          : " + a.fullName);
    showInfo("CNIC          : " + a.cnic);
    showInfo("Date of birth : " + a.dateOfBirth);
    showInfo("Mobile        : " + a.mobile);
    showInfo("Account type  : " + accountTypeLabel(a.accountType));
    showInfo("\nIn a real branch the officer now checks the original CNIC and NADRA biometrics.");
    if (!askYesNo("Do the CNIC and the person match these details?")) {
        showInfo("Not verified. The account stays pending.");
        logActivity("VERIFY_REFUSED account=" + to_string(number), bank.accounts[staffIndex].username);
        return;
    }
    verifyCustomer(bank.accounts, number);
    saveOrWarn(bank);
    logActivity("VERIFIED account=" + to_string(number), bank.accounts[staffIndex].username);
    showInfo("Account " + to_string(number) + " is verified. Withdrawals and transfers are now open.");
    alertCustomer(bank, number, "Your identity check is done. Withdrawals and transfers are now open.", false);
}

static void showHeld(const HeldTransfer& h) {
    showInfo("Hold " + padNumber(h.id, 4) + "  " + h.requestedAt + "  " + formatMoney(h.amount) +
             " from " + to_string(h.fromAccount) + " to " + to_string(h.toAccount));
    showInfo("           Reason: " + h.reason);
}

// Officer: call the customer, then either ask the manager to release the
// transfer, or stop it.
static void heldTransfersFlow(BankData& bank, int staffIndex) {
    printTitle("Held transfers (fraud check)");
    bool anyWaiting = false;
    for (size_t i = 0; i < bank.held.size(); i++) {
        if (bank.held[i].status == "WAITING") {
            showHeld(bank.held[i]);
            anyWaiting = true;
        }
    }
    if (!anyWaiting) {
        showInfo("No transfers are waiting for a check.");
        return;
    }

    int id = 0;
    int index = -1;
    while (true) {
        if (!askNumber("Hold number to check (0 to cancel): ", id)) {
            return;
        }
        index = findHeld(bank.held, id);
        if (index != -1 && bank.held[index].status == "WAITING") {
            break;
        }
        showError("That transfer is not waiting for a check.");
    }

    HeldTransfer h = bank.held[index];
    int fromIndex = findAccountByNumber(bank.accounts, h.fromAccount);
    printTitle("Check hold " + padNumber(h.id, 4));
    showInfo("Customer : " + bank.accounts[fromIndex].fullName + " (" + to_string(h.fromAccount) +
             "), mobile " + bank.accounts[fromIndex].mobile);
    showInfo("Amount   : " + formatMoney(h.amount) + " to " + to_string(h.toAccount));
    showInfo("Reason   : " + h.reason);
    showInfo("\nCall the customer on the registered mobile number and ask if they made this transfer.");
    int choice = showMenu("What did the customer say?",
                          {"They made it: ask the manager to release it",
                           "They did not make it: stop the transfer", "Not checked yet: back"});
    string staff = bank.accounts[staffIndex].username;
    if (choice == 1) {
        int approvalId = 0;
        string problem = recommendRelease(bank, h.id, staff, approvalId);
        if (problem != "") {
            showError(problem);
            return;
        }
        saveOrWarn(bank);
        logActivity("HOLD_RECOMMENDED hold=" + padNumber(h.id, 4), staff);
        showInfo("Sent to the manager for approval (request " + padNumber(approvalId, 4) + ").");
    } else if (choice == 2) {
        rejectHeld(bank, h.id, staff);
        saveOrWarn(bank);
        logActivity("HOLD_REJECTED hold=" + padNumber(h.id, 4), staff);
        showInfo("The transfer was stopped. The money stays with the customer.");
        alertCustomer(bank, h.fromAccount, "The bank stopped your transfer of " + formatMoney(h.amount) + " to " +
                      maskAccount(h.toAccount) + ". The money is back in your available balance. If you did not "
                      "ask for it, change your password at once.", false);
    }
}

// Officer: unlocking needs a second person, so the officer can only ask.
static void requestUnlockFlow(BankData& bank, int staffIndex) {
    printTitle("Ask to unlock an account");
    showInfo("Unlocking needs two people: you ask, and a manager approves.");
    bool anyLocked = false;
    for (size_t i = 0; i < bank.accounts.size(); i++) {
        if (bank.accounts[i].locked) {
            showInfo(to_string(bank.accounts[i].accountNumber) + "  " + bank.accounts[i].username);
            anyLocked = true;
        }
    }
    if (!anyLocked) {
        showInfo("No accounts are locked.");
        return;
    }

    int number = 0;
    while (true) {
        if (!askNumber("Account number to unlock (0 to cancel): ", number)) {
            return;
        }
        int index = findAccountByNumber(bank.accounts, number);
        if (index != -1 && bank.accounts[index].locked) {
            break;
        }
        showError("That account is not locked.");
    }

    string note = "";
    while (true) {
        note = readLine("Note for the manager, like \"Customer came with CNIC\" (0 to cancel): ");
        if (note == "0") {
            return;
        }
        if (note.size() >= 5 && isSafeText(note, 120)) {
            break;
        }
        showError("Please write 5 to 120 normal characters (no | sign).");
    }

    int approvalId = 0;
    string problem = requestApproval(bank, "UNLOCK", number, note, bank.accounts[staffIndex].username, approvalId);
    if (problem != "") {
        showError(problem);
        return;
    }
    saveOrWarn(bank);
    logActivity("UNLOCK_REQUESTED account=" + to_string(number), bank.accounts[staffIndex].username);
    showInfo("Unlock request sent to the manager (request " + padNumber(approvalId, 4) + ").");
}

static void complaintsDeskFlow(BankData& bank, int staffIndex) {
    printTitle("Open complaints");
    vector<int> open = openComplaints(bank.complaints);
    if (open.empty()) {
        showInfo("No open complaints.");
        return;
    }
    for (size_t i = 0; i < open.size(); i++) {
        const Complaint& c = bank.complaints[open[i]];
        showInfo(padNumber(c.id, 6) + "  " + c.createdAt + "  account " + to_string(c.accountNumber) +
                 "  " + c.category);
        vector<string> lines = wrapText(c.text, 60);
        for (size_t j = 0; j < lines.size(); j++) {
            showInfo("        " + lines[j]);
        }
    }

    int ticket = 0;
    while (true) {
        if (!askNumber("Complaint number to answer (0 to cancel): ", ticket)) {
            return;
        }
        int index = findComplaint(bank.complaints, ticket);
        if (index != -1 && bank.complaints[index].status == "OPEN") {
            break;
        }
        showError("That complaint is not open.");
    }

    string staff = bank.accounts[staffIndex].username;
    while (true) {
        string reply = readLine("Reply to the customer (0 to cancel): ");
        if (reply == "0") {
            return;
        }
        string problem = closeComplaint(bank.complaints, ticket, reply, staff);
        if (problem == "") {
            int account = bank.complaints[findComplaint(bank.complaints, ticket)].accountNumber;
            saveOrWarn(bank);
            logActivity("COMPLAINT_CLOSED ticket=" + padNumber(ticket, 6), staff);
            showInfo("Reply sent and complaint " + padNumber(ticket, 6) + " closed.");
            alertCustomer(bank, account, "Reply to complaint " + padNumber(ticket, 6) + ": " + reply, false);
            return;
        }
        showError(problem);
    }
}

// Shows the newest log lines, after checking every seal in the whole log.
static void activityScreen() {
    printTitle("Recent activity (last 15)");
    int sealed = 0;
    int older = 0;
    string problem = checkActivityLog(sealed, older);
    if (problem == "") {
        showInfo("Activity log seal: OK (" + to_string(sealed) + " sealed lines" +
                 (older > 0 ? ", " + to_string(older) + " older lines without seals" : string("")) + ").");
    } else {
        showError("Activity log seal: BROKEN. " + problem);
        showError("Someone changed the log file. Keep a copy and report it to the branch manager.");
        logActivity("LOG_SEAL_BROKEN", "-");
    }
    vector<string> lines = lastActivityLines(15);
    for (size_t i = 0; i < lines.size(); i++) {
        showInfo(lines[i]);
    }
}

static void officerMenu(BankData& bank, int index) {
    while (true) {
        int choice = showMenu("Bank officer: " + bank.accounts[index].fullName,
                              {"View all accounts", "Verify a new customer", "Held transfers (fraud check)",
                               "Ask to unlock an account", "Complaints", "Recent activity log", "Log out"});
        if (sessionTimedOut(bank, index)) {
            return;
        }
        if (choice == 7) {
            logActivity("LOGOUT", bank.accounts[index].username);
            showInfo("Logged out.");
            return;
        }

        if (choice == 1) allAccountsScreen(bank);
        else if (choice == 2) verifyCustomerFlow(bank, index);
        else if (choice == 3) heldTransfersFlow(bank, index);
        else if (choice == 4) requestUnlockFlow(bank, index);
        else if (choice == 5) complaintsDeskFlow(bank, index);
        else if (choice == 6) activityScreen();
        pressEnterToContinue();
    }
}

static void showApproval(const BankData& bank, const Approval& a) {
    if (a.kind == "RELEASE") {
        int h = findHeld(bank.held, a.target);
        string what = (h == -1) ? "missing hold" :
                      formatMoney(bank.held[h].amount) + " from " + to_string(bank.held[h].fromAccount) +
                      " to " + to_string(bank.held[h].toAccount) + " (" + bank.held[h].reason + ")";
        showInfo("Request " + padNumber(a.id, 4) + "  Release hold " + padNumber(a.target, 4) + ": " + what);
    } else {
        showInfo("Request " + padNumber(a.id, 4) + "  Unlock account " + to_string(a.target) + ": " + a.note);
    }
    showInfo("             Asked by " + a.maker + " at " + a.createdAt);
}

// Manager: approves or rejects what an officer asked for (maker-checker).
static void approvalsFlow(BankData& bank, int managerIndex) {
    printTitle("Requests waiting for approval");
    vector<int> waiting = waitingApprovals(bank.approvals);
    if (waiting.empty()) {
        showInfo("Nothing is waiting for approval.");
        return;
    }
    for (size_t i = 0; i < waiting.size(); i++) {
        showApproval(bank, bank.approvals[waiting[i]]);
    }

    int id = 0;
    while (true) {
        if (!askNumber("Request number to decide (0 to cancel): ", id)) {
            return;
        }
        int index = findApproval(bank.approvals, id);
        if (index != -1 && bank.approvals[index].status == "WAITING") {
            break;
        }
        showError("That request is not waiting.");
    }
    int choice = showMenu("Decision", {"Approve", "Reject", "Back"});
    if (choice == 3) {
        return;
    }

    string manager = bank.accounts[managerIndex].username;
    Transaction made;
    string problem = decideApproval(bank, id, manager, choice == 1, made);
    saveOrWarn(bank);
    if (problem != "") {
        showError(problem);
        return;
    }
    const Approval& a = bank.approvals[findApproval(bank.approvals, id)];
    logActivity(string(choice == 1 ? "APPROVED" : "REJECTED") + " request=" + padNumber(id, 4), manager);

    if (a.kind == "RELEASE") {
        HeldTransfer h = bank.held[findHeld(bank.held, a.target)];
        if (choice == 1) {
            int fromIndex = findAccountByNumber(bank.accounts, h.fromAccount);
            saveReceipt(receiptFileName(made.id), buildReceipt(bank.accounts[fromIndex], made));
            showInfo("Released. " + formatMoney(h.amount) + " sent to " + maskAccount(h.toAccount) + ".");
            showInfo("Receipt saved: " + receiptFileName(made.id));
            int toIndex = findAccountByNumber(bank.accounts, h.toAccount);
            alertCustomer(bank, h.fromAccount, "Your transfer of " + formatMoney(h.amount) + " to " +
                          maskAccount(h.toAccount) + " passed the security check and was sent. Balance " +
                          formatMoney(made.balanceAfter) + ". Receipt " + padNumber(made.id, 6) + ".", false);
            alertCustomer(bank, h.toAccount, formatMoney(h.amount) + " received from " + maskAccount(h.fromAccount) +
                          ". Balance " + formatMoney(bank.accounts[toIndex].balance) + ".", false);
        } else {
            showInfo("Rejected. The transfer was stopped and the money stays with the customer.");
            alertCustomer(bank, h.fromAccount, "The bank stopped your transfer of " + formatMoney(h.amount) + " to " +
                          maskAccount(h.toAccount) + ". The money is back in your available balance.", false);
        }
    } else {
        if (choice == 1) {
            showInfo("Account " + to_string(a.target) + " is unlocked. The customer can log in again.");
            alertCustomer(bank, a.target, "Your account was unlocked by the bank." + NOT_YOU, false);
        } else {
            showInfo("Rejected. The account stays locked.");
        }
    }
}

static void managerMenu(BankData& bank, int index) {
    while (true) {
        int waiting = (int)waitingApprovals(bank.approvals).size();
        int choice = showMenu("Branch manager: " + bank.accounts[index].fullName,
                              {"View all accounts", "Requests waiting for approval (" + to_string(waiting) + ")",
                               "Total money in the bank", "Recent activity log", "Log out"});
        if (sessionTimedOut(bank, index)) {
            return;
        }
        if (choice == 5) {
            logActivity("LOGOUT", bank.accounts[index].username);
            showInfo("Logged out.");
            return;
        }

        if (choice == 1) allAccountsScreen(bank);
        else if (choice == 2) approvalsFlow(bank, index);
        else if (choice == 3) showInfo("\nTotal of all balances: " + formatMoney(bankTotal(bank.accounts)));
        else if (choice == 4) activityScreen();
        pressEnterToContinue();
    }
}

// =====================================================================
// Screens anyone can use
// =====================================================================

static void verifyReceiptFlow(const BankData& bank) {
    printTitle("Verify a receipt");
    showInfo("Checks a receipt file in the receipts folder against the bank's records.");
    int number = 0;
    if (!askNumber("Receipt number (0 to cancel): ", number)) {
        return;
    }
    string fileName = receiptFileName(number);
    string problem = verifyReceipt(fileName, bank.transactions);
    if (problem == "") {
        showInfo("VALID: " + fileName + " matches the bank's records.");
    } else {
        showInfo("NOT VALID: " + problem);
        logActivity("RECEIPT_CHECK_FAILED receipt=" + padNumber(number, 6), "-");
    }
}

// Lost phone: block an account without logging in, like calling the bank's helpline.
static void blockByDetailsFlow(BankData& bank) {
    printTitle("Block an account (lost phone)");
    showInfo("Lost your phone, or think someone else is using your account? Block it now.");
    showInfo("We need your username, CNIC and date of birth. Type 0 to cancel.");
    string username = readLine("Username: ");
    if (username == "0") return;
    string cnic = readLine("CNIC: ");
    if (cnic == "0") return;
    string dateOfBirth = readLine("Date of birth (DD-MM-YYYY): ");
    if (dateOfBirth == "0") return;

    int index = -1;
    if (blockByDetails(bank.accounts, username, cnic, dateOfBirth, index)) {
        saveOrWarn(bank);
        logActivity("BLOCKED_FROM_MAIN_MENU", bank.accounts[index].username);
        alertCustomer(bank, bank.accounts[index].accountNumber,
                      "Your account was blocked from the main menu (lost phone). Visit a branch officer with "
                      "your CNIC to unblock it.", false);
    } else {
        logActivity("BLOCK_REQUEST_NO_MATCH", "-");
    }
    // The same answer either way, so this screen cannot be used to find out who has an account.
    showInfo("If these details match an account, it is now blocked. Visit a branch officer with your CNIC "
             "to unblock it.");
}

static void switchPhoneFlow() {
    currentDevice = newDeviceId();
    printTitle("Switch to another phone (simulation)");
    showInfo("You are now using a different phone (simulation). Device: " + currentDevice);
    showInfo("Logging in on a new device sends an alert and blocks money out for 2 hours.");
}

static void createStaff(BankData& bank, const string& role, const string& label) {
    while (true) {
        AccountForm form;
        form.fullName = askFullName(label + " full name: ");
        form.username = askFreeUsername(bank, label + " username: ");
        if (form.fullName == "" || form.username == "") {
            showError("The bank needs this person before it can open.");
            continue;
        }
        form.password = askNewPassword(form.username);
        int index = -1;
        string problem = createAccount(bank.accounts, form, role, index);
        if (problem != "") {
            showError(problem);
            continue;
        }
        saveOrWarn(bank);
        logActivity(toUpperCase(role) + "_CREATED", form.username);
        showInfo(label + " account created.\n");
        return;
    }
}

void firstRunSetup(BankData& bank) {
    bool needOfficer = !hasRole(bank.accounts, "officer");
    bool needManager = !hasRole(bank.accounts, "manager");
    if (!needOfficer && !needManager) {
        return;
    }
    printTitle("Welcome! First, set up the bank staff");
    showInfo("Two people run the branch: an officer (verifies customers, checks held transfers,");
    showInfo("answers complaints) and a manager (approves what the officer asks for).");
    showInfo("Nobody can both ask for and approve the same thing (maker-checker).\n");
    if (needOfficer) createStaff(bank, "officer", "Officer");
    if (needManager) createStaff(bank, "manager", "Manager");
}

void mainMenu(BankData& bank) {
    currentDevice = loadOrCreateDeviceId();
    while (true) {
        if (!hasCustomers(bank.accounts)) {
            showInfo("\nTip: new here? Choose 1 to open your account first.");
        }
        int choice = showMenu(BANK_NAME + " - Main menu",
                              {"Open a new account", "Log in", "Verify a receipt", "Block an account (lost phone)",
                               "Switch to another phone (simulation)", "Exit"});
        if (choice == 1) {
            openAccountAndStart(bank);
        } else if (choice == 2) {
            loginFlow(bank);
        } else if (choice == 3) {
            verifyReceiptFlow(bank);
        } else if (choice == 4) {
            blockByDetailsFlow(bank);
        } else if (choice == 5) {
            switchPhoneFlow();
        } else {
            showInfo("Goodbye.");
            return;
        }
    }
}
