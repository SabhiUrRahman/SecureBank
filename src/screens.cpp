#include "screens.h"
#include "config.h"
#include "ui.h"
#include "utils.h"
#include "security.h"
#include "storage.h"
#include "bank.h"
#include "auth.h"
#include "receipt.h"

#include <iostream>
#include <iomanip>
#include <string>
#include <vector>

using namespace std;

// Some screens open other screens, so they are declared here first.
static void openAccountAndStart(BankData& bank);
static void customerMenu(BankData& bank, int index);
static void adminMenu(BankData& bank, int index);
static void cashFlow(BankData& bank, int index, bool isDeposit);

// =====================================================================
// Small helpers shared by many screens
// =====================================================================

static void saveOrWarn(const BankData& bank) {
    if (!saveBank(bank)) {
        showError("The data files could not be saved.");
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

// Money only leaves an account after the owner types the password again.
static bool confirmWithPassword(const BankData& bank, int index) {
    const Account& me = bank.accounts[index];
    string password = readPassword("Enter your password to confirm: ");
    if (passwordMatches(password, me.salt, me.passwordHash)) {
        return true;
    }
    logActivity("CONFIRM_PASSWORD_WRONG", me.username);
    showError("Wrong password. Nothing was sent.");
    return false;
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
}

static void offerDeposit(BankData& bank, int index) {
    if (askYesNo("Deposit money now?")) {
        cashFlow(bank, index, true);
    }
}

// =====================================================================
// Opening an account and logging in
// =====================================================================

// Returns the index of the new account, or -1 if the user cancelled.
static int openAccountFlow(BankData& bank) {
    printTitle("Open a new account");
    showInfo("3 short steps: your name, a username and a password.");
    showInfo("Type 0 at any step to cancel.\n");

    string fullName = askFullName("Step 1 - Your full name: ");
    if (fullName == "") {
        showInfo("Cancelled. No account was opened.");
        return -1;
    }
    string username = askFreeUsername(bank, "Step 2 - Choose a username (4-20 letters, digits or _): ");
    if (username == "") {
        showInfo("Cancelled. No account was opened.");
        return -1;
    }
    showInfo("Step 3 - Choose a password: at least 8 characters, with a letter and a digit.");
    string password = askNewPassword(username);

    printTitle("Please check your details");
    showInfo("Full name : " + fullName);
    showInfo("Username  : " + username);
    if (!askYesNo("Open this account?")) {
        showInfo("Cancelled. No account was opened.");
        return -1;
    }

    int index = -1;
    string problem = createAccount(bank.accounts, username, fullName, password, "customer", index);
    if (problem != "") {
        showError(problem);
        return -1;
    }
    saveOrWarn(bank);
    logActivity("ACCOUNT_CREATED", username);
    showInfo("\nYour account is open. Your account number is " +
             to_string(bank.accounts[index].accountNumber) + ".");
    showInfo("Share this number with people who send you money. Never share your password.");
    return index;
}

// A new customer goes straight from opening the account to using it.
static void openAccountAndStart(BankData& bank) {
    int index = openAccountFlow(bank);
    if (index == -1) {
        return;
    }
    logActivity("LOGIN_OK new account", bank.accounts[index].username);
    showInfo("You are now logged in. Your balance is Rs 0.00.");
    if (askYesNo("Make your first deposit now?")) {
        cashFlow(bank, index, true);
    }
    customerMenu(bank, index);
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
            if (bank.accounts[index].role == "admin") {
                adminMenu(bank, index);
            } else {
                customerMenu(bank, index);
            }
            return;
        }

        showError(problem);
        if (event == "ACCOUNT_LOCKED" || event == "LOGIN_WHILE_LOCKED") {
            return;                          // only the admin can help now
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
    printTitle(isDeposit ? "Deposit" : "Withdraw");

    if (!isDeposit && bank.accounts[index].balance == 0) {
        showError("Your balance is Rs 0.00, so there is nothing to withdraw.");
        offerDeposit(bank, index);
        return;
    }
    showInfo("Balance: " + formatMoney(bank.accounts[index].balance));
    string prompt = isDeposit ? "Amount to deposit (Rs, 0 to cancel): "
                              : "Amount to withdraw (Rs, 0 to cancel): ";

    while (true) {
        Paisa amount = 0;
        if (!askAmount(prompt, amount)) {
            showInfo("Cancelled. Nothing changed.");
            return;
        }
        Transaction made;
        string problem = isDeposit ? deposit(bank.accounts, bank.transactions, index, amount, made)
                                   : withdraw(bank.accounts, bank.transactions, index, amount, made);
        if (problem == "") {
            finishTransaction(bank, index, made, isDeposit ? "DEPOSIT" : "WITHDRAW");
            return;
        }
        showError(problem);                  // over the limit or not enough money: ask again
    }
}

static void transferFlow(BankData& bank, int index) {
    printTitle("Transfer money");
    if (bank.accounts[index].balance == 0) {
        showError("Your balance is Rs 0.00. Deposit money before sending any.");
        offerDeposit(bank, index);
        return;
    }
    showInfo("Balance: " + formatMoney(bank.accounts[index].balance));

    // Step 1: who gets the money?
    int toNumber = 0;
    while (true) {
        if (!askNumber("Receiver account number (0 to cancel): ", toNumber)) {
            showInfo("Cancelled. Nothing was sent.");
            return;
        }
        string problem = checkReceiver(bank.accounts, index, toNumber);
        if (problem != "") {
            showError(problem);
            continue;
        }
        int toIndex = findAccountByNumber(bank.accounts, toNumber);
        showInfo("Receiver: " + maskName(bank.accounts[toIndex].fullName) +
                 " (" + maskAccount(toNumber) + ")");
        if (askYesNo("Is this the right person?")) {
            break;
        }
    }

    // Step 2: how much?
    Paisa amount = 0;
    while (true) {
        if (!askAmount("Amount to send (Rs, 0 to cancel): ", amount)) {
            showInfo("Cancelled. Nothing was sent.");
            return;
        }
        string problem = checkTransfer(bank.accounts, index, toNumber, amount);
        if (problem == "") {
            break;
        }
        showError(problem);
    }

    // Step 3: last check before money leaves the account.
    if (!askYesNo("Send " + formatMoney(amount) + " to " + maskAccount(toNumber) + "?")) {
        showInfo("Cancelled. Nothing was sent.");
        return;
    }
    if (!confirmWithPassword(bank, index)) {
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

static void balanceScreen(const BankData& bank, int index) {
    const Account& me = bank.accounts[index];
    printTitle("Your balance");
    showInfo("Balance        : " + formatMoney(me.balance));
    showInfo("Account number : " + to_string(me.accountNumber) + " (share it to receive money)");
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
}

static void customerMenu(BankData& bank, int index) {
    while (true) {
        const Account& me = bank.accounts[index];
        string title = "Welcome, " + me.fullName + "  |  " + maskAccount(me.accountNumber) +
                       "  |  " + formatMoney(me.balance);
        int choice = showMenu(title, {"Check balance", "Deposit", "Withdraw", "Transfer money",
                                      "Mini statement", "Change password", "Log out"});
        if (choice == 7) {
            logActivity("LOGOUT", me.username);
            showInfo("Logged out. See you soon.");
            return;
        }

        if (choice == 1) balanceScreen(bank, index);
        else if (choice == 2) cashFlow(bank, index, true);
        else if (choice == 3) cashFlow(bank, index, false);
        else if (choice == 4) transferFlow(bank, index);
        else if (choice == 5) statementScreen(bank, index);
        else if (choice == 6) changePasswordFlow(bank, index);
        pressEnterToContinue();
    }
}

// =====================================================================
// Admin screens
// =====================================================================

static void allAccountsScreen(const BankData& bank) {
    printTitle("All accounts");
    cout << left << setw(10) << "Number" << setw(16) << "Username" << setw(22) << "Name"
         << setw(10) << "Role" << right << setw(20) << "Balance" << "  Status\n";
    for (size_t i = 0; i < bank.accounts.size(); i++) {
        const Account& a = bank.accounts[i];
        cout << left << setw(10) << a.accountNumber << setw(16) << a.username
             << setw(22) << a.fullName << setw(10) << a.role
             << right << setw(20) << formatMoney(a.balance)
             << "  " << (a.locked ? "LOCKED" : "active") << "\n";
    }
}

static void unlockFlow(BankData& bank, int adminIndex) {
    printTitle("Unlock an account");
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
        string problem = unlockAccount(bank.accounts, number);
        if (problem == "") {
            break;
        }
        showError(problem);
    }
    saveOrWarn(bank);
    logActivity("UNLOCKED account=" + to_string(number), bank.accounts[adminIndex].username);
    showInfo("Account " + to_string(number) + " is unlocked. The customer can log in again.");
}

static void activityScreen() {
    printTitle("Recent activity (last 15)");
    vector<string> lines = lastActivityLines(15);
    for (size_t i = 0; i < lines.size(); i++) {
        showInfo(lines[i]);
    }
}

static void adminMenu(BankData& bank, int index) {
    while (true) {
        int choice = showMenu("Admin: " + bank.accounts[index].fullName,
                              {"View all accounts", "Unlock an account", "Total money in the bank",
                               "Recent activity log", "Log out"});
        if (choice == 5) {
            logActivity("LOGOUT", bank.accounts[index].username);
            showInfo("Logged out.");
            return;
        }

        if (choice == 1) allAccountsScreen(bank);
        else if (choice == 2) unlockFlow(bank, index);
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

void firstRunSetup(BankData& bank) {
    if (adminExists(bank.accounts)) {
        return;
    }
    printTitle("Welcome! First, set up the bank admin");
    showInfo("The admin can see all accounts and unlock locked ones.\n");
    while (true) {
        string fullName = askFullName("Admin full name: ");
        string username = askFreeUsername(bank, "Admin username: ");
        if (fullName == "" || username == "") {
            showError("The bank needs an admin before it can open.");
            continue;
        }
        string password = askNewPassword(username);
        int index = -1;
        string problem = createAccount(bank.accounts, username, fullName, password, "admin", index);
        if (problem != "") {
            showError(problem);
            continue;
        }
        saveOrWarn(bank);
        logActivity("ADMIN_CREATED", username);
        showInfo("Admin account created.");
        return;
    }
}

void mainMenu(BankData& bank) {
    while (true) {
        if (!hasCustomers(bank.accounts)) {
            showInfo("\nTip: new here? Choose 1 to open your account first.");
        }
        int choice = showMenu(BANK_NAME + " - Main menu", {"Open a new account", "Log in", "Verify a receipt", "Exit"});
        if (choice == 1) {
            openAccountAndStart(bank);
        } else if (choice == 2) {
            loginFlow(bank);
        } else if (choice == 3) {
            verifyReceiptFlow(bank);
        } else {
            showInfo("Goodbye.");
            return;
        }
    }
}
