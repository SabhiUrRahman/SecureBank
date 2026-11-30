// Simple tests for SecureBank. Each check prints PASS or FAIL.
// Run the SecureBank.Tests project: it exits with 0 only when everything passes.

#include <iostream>
#include <fstream>
#include <string>
#include <vector>
#include <cstdio>

#include "../src/types.h"
#include "../src/utils.h"
#include "../src/security.h"
#include "../src/bank.h"
#include "../src/auth.h"
#include "../src/receipt.h"

using namespace std;

int passed = 0;
int failed = 0;

void check(bool condition, const string& name) {
    if (condition) {
        passed++;
        cout << "PASS  " << name << "\n";
    } else {
        failed++;
        cout << "FAIL  " << name << "\n";
    }
}

void testMoney() {
    Paisa amount = 0;
    check(parseMoney("1500", amount) && amount == 150000, "parseMoney 1500");
    check(parseMoney("1500.5", amount) && amount == 150050, "parseMoney 1500.5");
    check(parseMoney("0.01", amount) && amount == 1, "parseMoney 0.01");
    check(!parseMoney("", amount), "parseMoney rejects empty text");
    check(!parseMoney("-5", amount), "parseMoney rejects a minus sign");
    check(!parseMoney("abc", amount), "parseMoney rejects letters");
    check(!parseMoney("1.234", amount), "parseMoney rejects three decimals");
    check(!parseMoney("1..2", amount), "parseMoney rejects two dots");
    check(!parseMoney("99999999999", amount), "parseMoney rejects huge numbers");

    check(formatMoney(150050) == "Rs 1,500.50", "formatMoney adds commas");
    check(formatMoney(5) == "Rs 0.05", "formatMoney small amount");
    check(formatMoney(100000000) == "Rs 1,000,000.00", "formatMoney one million");
}

void testMasking() {
    check(maskAccount(100002) == "**0002", "maskAccount hides all but 4 digits");
    check(maskName("Ali Khan") == "A** K***", "maskName keeps first letters");
    check(toUpperCase("SecureBank 1") == "SECUREBANK 1", "toUpperCase");
}

void testPasswords() {
    string salt = "0123456789abcdef";
    string hash = hashPassword("bank1234", salt);
    check(hash == hashPassword("bank1234", salt), "same password and salt give the same hash");
    check(hash != hashPassword("bank1235", salt), "a different password gives a different hash");
    check(hash != hashPassword("bank1234", "fedcba9876543210"), "a different salt gives a different hash");
    check(hash.find("bank1234") == string::npos, "hash does not contain the password");

    check(checkPasswordRules("abc1", "ali_k") != "", "short password rejected");
    check(checkPasswordRules("abcdefgh", "ali_k") != "", "password without digit rejected");
    check(checkPasswordRules("12345678", "ali_k") != "", "password without letter rejected");
    check(checkPasswordRules("ali_k2024x", "ali_k") != "", "password with username rejected");
    check(checkPasswordRules("garden42x", "ali_k") == "", "good password accepted");

    check(checkUsernameRules("ab") != "", "short username rejected");
    check(checkUsernameRules("ali khan") != "", "username with space rejected");
    check(checkUsernameRules("ali_k") == "", "good username accepted");
}

void testSignupAndLogin() {
    vector<Account> accounts;
    int index = -1;
    check(createAccount(accounts, "ali_k", "Ali Khan", "garden42x", "customer", index) == "",
          "signup works");
    check(accounts[0].passwordHash != "garden42x", "password is not stored as plain text");
    check(createAccount(accounts, "ALI_K", "Someone Else", "river77yy", "customer", index) != "",
          "same username with capitals is rejected");
    check(createAccount(accounts, "sara_m", "Sara|Malik", "river77yy", "customer", index) != "",
          "name with | is rejected");

    string event;
    check(login(accounts, "ali_k", "garden42x", index, event) == "" && index == 0,
          "login with the right password");

    string unknown = login(accounts, "nobody", "garden42x", index, event);
    string wrong = login(accounts, "ali_k", "wrong1234", index, event);
    check(unknown == wrong, "unknown user and wrong password give the same message");

    login(accounts, "ali_k", "wrong1234", index, event);
    login(accounts, "ali_k", "wrong1234", index, event);
    check(accounts[0].locked && event == "ACCOUNT_LOCKED", "3 wrong passwords lock the account");
    check(login(accounts, "ali_k", "garden42x", index, event) != "" && index == -1,
          "locked account cannot log in even with the right password");

    check(unlockAccount(accounts, accounts[0].accountNumber) == "", "admin can unlock");
    check(login(accounts, "ali_k", "garden42x", index, event) == "", "login works after unlock");

    check(changePassword(accounts[0], "wrong1234", "newpass99") != "", "change password needs the old one");
    check(changePassword(accounts[0], "garden42x", "newpass99") == "", "change password works");
    check(login(accounts, "ali_k", "newpass99", index, event) == "", "login with the new password");
}

void testMoneyMoves() {
    vector<Account> accounts;
    vector<Transaction> transactions;
    int ali = -1, sara = -1, admin = -1;
    createAccount(accounts, "ali_k", "Ali Khan", "garden42x", "customer", ali);
    createAccount(accounts, "sara_m", "Sara Malik", "river77yy", "customer", sara);
    createAccount(accounts, "boss", "Bank Admin", "admin2024x", "admin", admin);
    Transaction made;

    check(deposit(accounts, transactions, ali, 500000, made) == "" && accounts[ali].balance == 500000,
          "deposit Rs 5,000");
    check(deposit(accounts, transactions, ali, 0, made) != "", "deposit of zero rejected");
    check(deposit(accounts, transactions, ali, MAX_DEPOSIT + 1, made) != "", "deposit over limit rejected");
    check(deposit(accounts, transactions, admin, 100, made) != "", "admin account cannot hold money");

    check(withdraw(accounts, transactions, ali, 600000, made) != "" && accounts[ali].balance == 500000,
          "cannot withdraw more than the balance");
    check(withdraw(accounts, transactions, ali, 100050, made) == "" && accounts[ali].balance == 399950,
          "withdraw Rs 1,000.50");

    int aliNumber = accounts[ali].accountNumber;
    int saraNumber = accounts[sara].accountNumber;
    check(transfer(accounts, transactions, ali, aliNumber, 100, made) != "", "cannot transfer to yourself");
    check(transfer(accounts, transactions, ali, 999999, 100, made) != "", "cannot transfer to a missing account");
    check(transfer(accounts, transactions, ali, accounts[admin].accountNumber, 100, made) != "",
          "cannot transfer to an admin account");

    size_t before = transactions.size();
    check(transfer(accounts, transactions, ali, saraNumber, 150000, made) == "", "transfer Rs 1,500");
    check(accounts[ali].balance == 249950 && accounts[sara].balance == 150000, "both balances changed");
    check(transactions.size() == before + 2, "a transfer records two transactions");
    check(bankTotal(accounts) == 399950, "money is not created or lost by a transfer");

    accounts[sara].locked = true;
    check(transfer(accounts, transactions, ali, saraNumber, 100, made) != "", "cannot send to a locked account");
}

// The check functions are what the screens use to warn early. They must
// give the same answer as the real action, and never change anything.
void testChecks() {
    vector<Account> accounts;
    vector<Transaction> transactions;
    int admin = -1, ali = -1, sara = -1;
    createAccount(accounts, "boss", "Bank Admin", "admin2024x", "admin", admin);
    check(!hasCustomers(accounts), "a bank with only an admin has no customers");
    createAccount(accounts, "ali_k", "Ali Khan", "garden42x", "customer", ali);
    createAccount(accounts, "sara_m", "Sara Malik", "river77yy", "customer", sara);
    check(hasCustomers(accounts), "hasCustomers after a customer opens an account");

    Transaction made;
    deposit(accounts, transactions, ali, 300000, made);          // Rs 3,000
    size_t before = transactions.size();
    Paisa balance = accounts[ali].balance;

    check(checkWithdraw(accounts, ali, 100000) == "", "checkWithdraw allows Rs 1,000");
    check(checkWithdraw(accounts, ali, 400000).find("Not enough balance") == 0,
          "checkWithdraw explains a low balance");
    check(checkWithdraw(accounts, ali, MAX_WITHDRAW + 1).find("can be at most") != string::npos,
          "checkWithdraw explains the limit");
    check(checkDeposit(accounts, admin, 100) != "", "checkDeposit refuses the admin account");

    int saraNumber = accounts[sara].accountNumber;
    check(checkReceiver(accounts, ali, saraNumber) == "", "checkReceiver accepts another customer");
    check(checkReceiver(accounts, ali, accounts[ali].accountNumber) != "", "checkReceiver refuses yourself");
    check(checkReceiver(accounts, ali, 999999).find("not found") != string::npos,
          "checkReceiver refuses a missing account");
    check(checkTransfer(accounts, ali, saraNumber, 100000) == "", "checkTransfer allows Rs 1,000");
    check(checkTransfer(accounts, ali, saraNumber, 400000) != "", "checkTransfer refuses more than the balance");

    check(accounts[ali].balance == balance && transactions.size() == before,
          "checks never change balances or records");
}

void testReceipts() {
    vector<Account> accounts;
    vector<Transaction> transactions;
    int ali = -1;
    createAccount(accounts, "ali_k", "Ali Khan", "garden42x", "customer", ali);
    Transaction made;
    deposit(accounts, transactions, ali, 250000, made);

    string fileName = "tests/test_receipt.tmp";
    string text = buildReceipt(accounts[ali], made);
    check(saveReceipt(fileName, text), "receipt file saved");
    check(text.find(to_string(accounts[ali].accountNumber)) == string::npos,
          "receipt does not show the full account number");
    check(text.find("DEMO ONLY - NOT A REAL PAYMENT") != string::npos,
          "receipt says it is a demo, not a real payment");
    check(verifyReceipt(fileName, transactions) == "", "a real receipt is valid");

    // Someone edits the amount on the receipt...
    size_t at = text.find("Rs 2,500.00");
    string edited = text;
    edited.replace(at, 11, "Rs 9,500.00");
    saveReceipt(fileName, edited);
    string result = verifyReceipt(fileName, transactions);
    check(result.find("Amount was changed") != string::npos, "an edited amount is caught");

    remove(fileName.c_str());
    check(verifyReceipt(fileName, transactions) != "", "a missing receipt is reported");
}

int main() {
    testMoney();
    testMasking();
    testPasswords();
    testSignupAndLogin();
    testMoneyMoves();
    testChecks();
    testReceipts();

    cout << "\n" << passed << " passed, " << failed << " failed\n";
    return failed == 0 ? 0 : 1;
}
