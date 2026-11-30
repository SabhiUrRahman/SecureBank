// SecureBank: a learning project that simulates a small bank in the console.
// No real money, cards or bank data are ever used.

#include <iostream>
#include <iomanip>
#include <string>
#include <vector>
#include <cstdlib>
#include <ctime>

#include "types.h"
#include "utils.h"
#include "security.h"
#include "storage.h"
#include "bank.h"
#include "auth.h"
#include "receipt.h"

using namespace std;

vector<Account> accounts;
vector<Transaction> transactions;

void saveAll() {
    if (!saveAccounts(accounts) || !saveTransactions(transactions)) {
        cout << "Warning: the data files could not be saved.\n";
    }
}

void printTitle(const string& title) {
    cout << "\n";
    printLine();
    cout << "  " << title << "\n";
    printLine();
}

// Asks for a new password twice, so a typo does not lock the user out.
string askNewPassword(const string& username) {
    while (true) {
        string password = readPassword("Password: ");
        string problem = checkPasswordRules(password, username);
        if (problem != "") {
            cout << problem << "\n";
            continue;
        }
        string again = readPassword("Type the password again: ");
        if (again != password) {
            cout << "The two passwords are not the same. Try again.\n";
            continue;
        }
        return password;
    }
}

void firstRunSetup() {
    if (adminExists(accounts)) {
        return;
    }
    printTitle("First run: create the bank admin");
    cout << "The admin can see all accounts and unlock locked ones.\n\n";
    while (true) {
        string username = readLine("Admin username: ");
        string fullName = readLine("Admin full name: ");
        string problem = checkUsernameRules(username);
        if (problem != "") {
            cout << problem << "\n";
            continue;
        }
        string password = askNewPassword(username);
        int index = -1;
        problem = createAccount(accounts, username, fullName, password, "admin", index);
        if (problem != "") {
            cout << problem << "\n";
            continue;
        }
        saveAll();
        logActivity("ADMIN_CREATED", username);
        cout << "Admin account created.\n";
        return;
    }
}

void signUpScreen() {
    printTitle("Open a new account");
    cout << "Username: 4-20 letters, digits or _\n";
    cout << "Password: at least 8 characters with a letter and a digit\n\n";

    string username = readLine("Choose a username: ");
    string problem = checkUsernameRules(username);
    if (problem == "" && findAccountByUsername(accounts, username) != -1) {
        problem = "This username is already taken.";
    }
    if (problem != "") {
        cout << problem << "\n";
        return;
    }
    string fullName = readLine("Full name: ");
    string password = askNewPassword(username);

    int index = -1;
    problem = createAccount(accounts, username, fullName, password, "customer", index);
    if (problem != "") {
        cout << problem << "\n";
        return;
    }
    saveAll();
    logActivity("ACCOUNT_CREATED", username);
    cout << "\nAccount created. Your account number is " << accounts[index].accountNumber
         << ".\nYou can log in now.\n";
}

// Prints the receipt, saves it as a file and tells the user where it is.
void finishTransaction(int accountIndex, const Transaction& made, const string& event) {
    saveAll();
    logActivity(event + " receipt=" + padNumber(made.id, 6), accounts[accountIndex].username);

    string receipt = buildReceipt(accounts[accountIndex], made);
    string fileName = receiptFileName(made.id);
    cout << "\n" << receipt;
    if (saveReceipt(fileName, receipt)) {
        cout << "Receipt saved: " << fileName << "\n";
    } else {
        cout << "Warning: the receipt file could not be saved.\n";
    }
}

bool askAmount(const string& prompt, Paisa& amount) {
    string text = readLine(prompt);
    if (!parseMoney(text, amount) || amount <= 0) {
        cout << "Please enter an amount like 1500 or 1500.50\n";
        return false;
    }
    return true;
}

void depositScreen(int index) {
    printTitle("Deposit");
    Paisa amount = 0;
    if (!askAmount("Amount to deposit (Rs): ", amount)) return;
    Transaction made;
    string problem = deposit(accounts, transactions, index, amount, made);
    if (problem != "") {
        cout << problem << "\n";
        return;
    }
    finishTransaction(index, made, "DEPOSIT");
}

void withdrawScreen(int index) {
    printTitle("Withdraw");
    cout << "Balance: " << formatMoney(accounts[index].balance) << "\n";
    Paisa amount = 0;
    if (!askAmount("Amount to withdraw (Rs): ", amount)) return;
    Transaction made;
    string problem = withdraw(accounts, transactions, index, amount, made);
    if (problem != "") {
        cout << problem << "\n";
        return;
    }
    finishTransaction(index, made, "WITHDRAW");
}

void transferScreen(int index) {
    printTitle("Transfer money");
    cout << "Balance: " << formatMoney(accounts[index].balance) << "\n";

    string text = readLine("Receiver account number: ");
    if (!isDigitsOnly(text) || text.size() > 9) {
        cout << "An account number has digits only.\n";
        return;
    }
    int toNumber = stoi(text);
    int toIndex = findAccountByNumber(accounts, toNumber);
    if (toIndex == -1 || accounts[toIndex].role != "customer") {
        cout << "Receiver account not found.\n";
        return;
    }
    if (toIndex == index) {
        cout << "You cannot transfer to your own account.\n";
        return;
    }
    // Show only part of the name: enough to spot a wrong number.
    cout << "Receiver: " << maskName(accounts[toIndex].fullName)
         << " (" << maskAccount(toNumber) << ")\n";

    Paisa amount = 0;
    if (!askAmount("Amount to send (Rs): ", amount)) return;

    string answer = readLine("Send " + formatMoney(amount) + "? (y/n): ");
    if (toLowerCase(answer) != "y") {
        cout << "Transfer cancelled.\n";
        return;
    }
    // Ask for the password again before money leaves the account.
    string password = readPassword("Enter your password to confirm: ");
    if (!passwordMatches(password, accounts[index].salt, accounts[index].passwordHash)) {
        logActivity("TRANSFER_PASSWORD_WRONG", accounts[index].username);
        cout << "Wrong password. Transfer cancelled.\n";
        return;
    }

    Transaction made;
    string problem = transfer(accounts, transactions, index, toNumber, amount, made);
    if (problem != "") {
        cout << problem << "\n";
        return;
    }
    finishTransaction(index, made, "TRANSFER");
}

void statementScreen(int index) {
    printTitle("Mini statement (last 10)");
    vector<Transaction> list = lastTransactions(transactions, accounts[index].accountNumber, 10);
    if (list.empty()) {
        cout << "No transactions yet.\n";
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
    cout << "\nCurrent balance: " << formatMoney(accounts[index].balance) << "\n";
}

void changePasswordScreen(int index) {
    printTitle("Change password");
    string oldPassword = readPassword("Current password: ");
    if (!passwordMatches(oldPassword, accounts[index].salt, accounts[index].passwordHash)) {
        cout << "Your current password is not correct.\n";
        return;
    }
    cout << "Choose your new password.\n";
    string newPassword = askNewPassword(accounts[index].username);
    string problem = changePassword(accounts[index], oldPassword, newPassword);
    if (problem != "") {
        cout << problem << "\n";
        return;
    }
    saveAll();
    logActivity("PASSWORD_CHANGED", accounts[index].username);
    cout << "Password changed.\n";
}

void customerMenu(int index) {
    while (true) {
        printTitle("Welcome, " + accounts[index].fullName + "  |  Account " +
                   maskAccount(accounts[index].accountNumber));
        cout << "1. Check balance\n";
        cout << "2. Deposit\n";
        cout << "3. Withdraw\n";
        cout << "4. Transfer money\n";
        cout << "5. Mini statement\n";
        cout << "6. Change password\n";
        cout << "7. Log out\n";
        int choice = readMenuChoice("Choose: ", 1, 7);

        if (choice == 1) {
            cout << "\nBalance: " << formatMoney(accounts[index].balance) << "\n";
        } else if (choice == 2) {
            depositScreen(index);
        } else if (choice == 3) {
            withdrawScreen(index);
        } else if (choice == 4) {
            transferScreen(index);
        } else if (choice == 5) {
            statementScreen(index);
        } else if (choice == 6) {
            changePasswordScreen(index);
        } else {
            logActivity("LOGOUT", accounts[index].username);
            cout << "Logged out.\n";
            return;
        }
        pressEnterToContinue();
    }
}

void allAccountsScreen() {
    printTitle("All accounts");
    cout << left << setw(10) << "Number" << setw(16) << "Username" << setw(22) << "Name"
         << setw(10) << "Role" << right << setw(20) << "Balance" << "  Status\n";
    for (size_t i = 0; i < accounts.size(); i++) {
        const Account& a = accounts[i];
        cout << left << setw(10) << a.accountNumber << setw(16) << a.username
             << setw(22) << a.fullName << setw(10) << a.role
             << right << setw(20) << formatMoney(a.balance)
             << "  " << (a.locked ? "LOCKED" : "active") << "\n";
    }
}

void unlockScreen(int adminIndex) {
    printTitle("Unlock an account");
    bool anyLocked = false;
    for (size_t i = 0; i < accounts.size(); i++) {
        if (accounts[i].locked) {
            cout << accounts[i].accountNumber << "  " << accounts[i].username << "\n";
            anyLocked = true;
        }
    }
    if (!anyLocked) {
        cout << "No locked accounts.\n";
        return;
    }
    string text = readLine("Account number to unlock: ");
    if (!isDigitsOnly(text) || text.size() > 9) {
        cout << "An account number has digits only.\n";
        return;
    }
    int number = stoi(text);
    string problem = unlockAccount(accounts, number);
    if (problem != "") {
        cout << problem << "\n";
        return;
    }
    saveAll();
    logActivity("UNLOCKED account=" + text, accounts[adminIndex].username);
    cout << "Account " << number << " is unlocked.\n";
}

void adminMenu(int index) {
    while (true) {
        printTitle("Admin: " + accounts[index].fullName);
        cout << "1. View all accounts\n";
        cout << "2. Unlock an account\n";
        cout << "3. Total money in the bank\n";
        cout << "4. Recent activity log\n";
        cout << "5. Log out\n";
        int choice = readMenuChoice("Choose: ", 1, 5);

        if (choice == 1) {
            allAccountsScreen();
        } else if (choice == 2) {
            unlockScreen(index);
        } else if (choice == 3) {
            cout << "\nTotal of all balances: " << formatMoney(bankTotal(accounts)) << "\n";
        } else if (choice == 4) {
            printTitle("Recent activity (last 15)");
            vector<string> lines = lastActivityLines(15);
            for (size_t i = 0; i < lines.size(); i++) {
                cout << lines[i] << "\n";
            }
        } else {
            logActivity("LOGOUT", accounts[index].username);
            cout << "Logged out.\n";
            return;
        }
        pressEnterToContinue();
    }
}

void loginScreen() {
    printTitle("Log in");
    string username = readLine("Username: ");
    string password = readPassword("Password: ");

    int index = -1;
    string event = "";
    string problem = login(accounts, username, password, index, event);
    saveAll();                                   // failed-login counts are saved too
    logActivity(event, username);

    if (problem != "") {
        cout << problem << "\n";
        return;
    }
    if (accounts[index].role == "admin") {
        adminMenu(index);
    } else {
        customerMenu(index);
    }
}

void verifyScreen() {
    printTitle("Verify a receipt");
    cout << "Checks a receipt file in the receipts folder against the bank's records.\n";
    string text = readLine("Receipt number (for example 12): ");
    if (!isDigitsOnly(text) || text.size() > 9) {
        cout << "A receipt number has digits only.\n";
        return;
    }
    string fileName = receiptFileName(stoi(text));
    string problem = verifyReceipt(fileName, transactions);
    if (problem == "") {
        cout << "VALID: " << fileName << " matches the bank's records.\n";
    } else {
        cout << "NOT VALID: " << problem << "\n";
        logActivity("RECEIPT_CHECK_FAILED receipt=" + text, "-");
    }
}

int main() {
    srand((unsigned int)time(0));

    if (!foldersAreWritable()) {
        cout << "SecureBank cannot write to its data/ and receipts/ folders.\n";
        cout << "Run it from the project folder (Visual Studio does this for you).\n";
        return 1;
    }

    int damaged = loadAccounts(accounts) + loadTransactions(transactions);
    if (damaged > 0) {
        cout << "Warning: " << damaged << " damaged line(s) in the data files were skipped.\n";
    }

    cout << "\n==================================================\n";
    cout << "                    SECUREBANK\n";
    cout << "     A learning project. Not a real bank.\n";
    cout << "==================================================\n";

    firstRunSetup();

    while (true) {
        printTitle("Main menu");
        cout << "1. Open a new account\n";
        cout << "2. Log in\n";
        cout << "3. Verify a receipt\n";
        cout << "4. Exit\n";
        int choice = readMenuChoice("Choose: ", 1, 4);

        if (choice == 1) {
            signUpScreen();
        } else if (choice == 2) {
            loginScreen();
        } else if (choice == 3) {
            verifyScreen();
        } else {
            cout << "Goodbye.\n";
            return 0;
        }
    }
}
