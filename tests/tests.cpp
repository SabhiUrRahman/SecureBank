// Simple tests for SecureBank. Each check prints PASS or FAIL.
// Run the SecureBank.Tests project: it exits with 0 only when everything passes.

#include <iostream>
#include <fstream>
#include <string>
#include <vector>
#include <cstdio>

#include "../src/types.h"
#include "../src/utils.h"
#include "../src/kyc.h"
#include "../src/security.h"
#include "../src/bank.h"
#include "../src/auth.h"
#include "../src/receipt.h"
#include "../src/payees.h"
#include "../src/alerts.h"
#include "../src/fraud.h"
#include "../src/review.h"
#include "../src/complaints.h"
#include "../src/sha256.h"
#include "../src/statement.h"
#include "../src/storage.h"

#include <ctime>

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

// ---------- helpers that open accounts for the tests ----------

int nextCnic = 1;

// A complete, valid customer form with made-up details.
AccountForm customerForm(const string& username, const string& name, const string& password) {
    AccountForm form;
    form.fullName = name;
    form.cnic = "00000-" + padNumber(nextCnic, 7) + "-1";
    form.dateOfBirth = "15-08-2001";
    form.mobile = "0300-" + padNumber(nextCnic, 7);
    form.accountType = "current";
    form.username = username;
    form.password = password;
    form.pin = "2580";
    nextCnic++;
    return form;
}

// Opens a customer account and marks it verified, as a bank officer would.
int addCustomer(vector<Account>& accounts, const string& username, const string& name,
                const string& password, const string& type = "current") {
    AccountForm form = customerForm(username, name, password);
    form.accountType = type;
    int index = -1;
    createAccount(accounts, form, "customer", index);
    if (index != -1) {
        verifyCustomer(accounts, accounts[index].accountNumber);
    }
    return index;
}

int addStaff(vector<Account>& accounts, const string& username, const string& name,
             const string& password, const string& role) {
    AccountForm form;
    form.fullName = name;
    form.username = username;
    form.password = password;
    int index = -1;
    createAccount(accounts, form, role, index);
    return index;
}

int addAdmin(vector<Account>& accounts, const string& username, const string& name, const string& password) {
    return addStaff(accounts, username, name, password, "officer");
}

// ---------- tests ----------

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
    check(maskDigits("00000-1234567-1", 4) == "*****-****567-1", "CNIC masked except the last 4 digits");
    check(maskDigits("0300-1234567", 4) == "****-***4567", "mobile masked except the last 4 digits");
    check(keepDigits("0300-123 4567") == "03001234567", "keepDigits");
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

void testIdentityChecks() {
    string clean;
    check(checkCnic("00000-1234567-1", clean) == "" && clean == "00000-1234567-1", "CNIC with dashes");
    check(checkCnic("0000012345671", clean) == "" && clean == "00000-1234567-1", "CNIC without dashes is tidied");
    check(checkCnic("00000-123456-1", clean) != "", "CNIC with 12 digits rejected");
    check(checkCnic("00000-1234567-X", clean) != "", "CNIC with a letter rejected");
    check(checkCnic("0000-01234567-1", clean) != "", "CNIC with dashes in the wrong place rejected");
    check(checkCnic("35202-1234567-1", clean).find("practice CNIC") != string::npos,
          "real-looking CNIC refused: only practice numbers starting 00000");

    check(checkMobile("03001234567", clean) == "" && clean == "0300-1234567", "mobile without dash is tidied");
    check(checkMobile("+92 300 1234567", clean) == "" && clean == "0300-1234567", "mobile with +92");
    check(checkMobile("0300-123456", clean) != "", "mobile with 10 digits rejected");
    check(checkMobile("04001234567", clean) != "", "mobile not starting with 03 rejected");

    check(isLeapYear(2024) && !isLeapYear(2025) && !isLeapYear(1900) && isLeapYear(2000), "leap years");
    int d = 0, m = 0, y = 0;
    check(parseDate("29-02-2024", d, m, y), "29 February in a leap year exists");
    check(!parseDate("29-02-2025", d, m, y), "29 February 2025 does not exist");
    check(!parseDate("31-04-2001", d, m, y), "31 April does not exist");
    check(ageOn(15, 8, 2001, 14, 8, 2019) == 17 && ageOn(15, 8, 2001, 15, 8, 2019) == 18,
          "age goes up on the birthday itself");
    check(checkDateOfBirthOn("16-08-2001", clean, 15, 8, 2019).find("18 or older") != string::npos,
          "one day short of 18 is refused");
    check(checkDateOfBirthOn("15-08-2001", clean, 15, 8, 2019) == "" && clean == "15-08-2001",
          "exactly 18 is accepted");
    check(checkDateOfBirthOn("01/03/1999", clean, 30, 11, 2026) == "" && clean == "01-03-1999",
          "date with slashes is tidied");
    check(checkDateOfBirthOn("01-01-2030", clean, 30, 11, 2026) != "", "date in the future refused");

    check(isValidIban("GB82 WEST 1234 5698 7654 32"), "the standard example IBAN is valid");
    check(!isValidIban("GB82 WEST 1234 5698 7654 33"), "one wrong digit breaks the IBAN check");
    string iban = makeIban(100002);
    check(iban.size() == 24 && iban.substr(0, 2) == "PK" && iban.substr(4, 4) == "DEMO",
          "our IBAN: PK + 2 check digits + DEMO + 16 digits");
    check(isValidIban(iban) && isValidIban(makeIban(123456)), "our IBANs pass the check");
    check(formatIban("PK36DEMO0000000000100002") == "PK36 DEMO 0000 0000 0010 0002", "IBAN shown in groups of 4");
}

void testPinRules() {
    check(checkPinRules("2580") == "", "good PIN accepted");
    check(checkPinRules("258") != "" && checkPinRules("25801") != "" && checkPinRules("25a0") != "",
          "PIN must be exactly 4 digits");
    check(checkPinRules("1111") != "", "PIN with one digit four times rejected");
    check(checkPinRules("1234") != "" && checkPinRules("4321") != "", "PIN with digits in a row rejected");
}

void testOpeningAccounts() {
    vector<Account> accounts;
    int index = -1;
    AccountForm form = customerForm("ali_k", "Ali Khan", "garden42x");
    check(createAccount(accounts, form, "customer", index) == "", "opening an account works");
    check(!accounts[0].verified, "a new customer starts with the identity check pending");
    check(accounts[0].passwordHash != "garden42x" && accounts[0].pinHash != "2580",
          "password and PIN are not stored as plain text");

    AccountForm same = customerForm("ali_k2", "Ali Khan", "garden42x");
    same.cnic = form.cnic;
    check(createAccount(accounts, same, "customer", index).find("CNIC already exists") != string::npos,
          "one account per CNIC");

    AccountForm young = customerForm("young_1", "Young Person", "garden42x");
    young.dateOfBirth = "01-01-2015";
    check(createAccount(accounts, young, "customer", index) != "", "under 18 cannot open an account");

    AccountForm badType = customerForm("type_1", "Type Person", "garden42x");
    badType.accountType = "gold";
    check(createAccount(accounts, badType, "customer", index) != "", "unknown account type rejected");

    AccountForm badPin = customerForm("pin_1", "Pin Person", "garden42x");
    badPin.pin = "1234";
    check(createAccount(accounts, badPin, "customer", index) != "", "weak PIN rejected at opening");

    check(createAccount(accounts, customerForm("ALI_K", "Someone Else", "river77yy"), "customer", index) != "",
          "same username with capitals is rejected");
    check(createAccount(accounts, customerForm("sara_m", "Sara|Malik", "river77yy"), "customer", index) != "",
          "name with | is rejected");

    check(verifyCustomer(accounts, accounts[0].accountNumber) == "" && accounts[0].verified,
          "an officer can verify a customer");
    check(verifyCustomer(accounts, accounts[0].accountNumber) != "", "verifying twice is refused");
}

void testLogin() {
    vector<Account> accounts;
    addCustomer(accounts, "ali_k", "Ali Khan", "garden42x");
    int index = -1;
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

    check(unlockAccount(accounts, accounts[0].accountNumber) == "", "officer can unlock");
    check(login(accounts, "ali_k", "garden42x", index, event) == "", "login works after unlock");

    check(changePassword(accounts[0], "wrong1234", "newpass99") != "", "change password needs the old one");
    check(changePassword(accounts[0], "garden42x", "newpass99") == "", "change password works");
    check(login(accounts, "ali_k", "newpass99", index, event) == "", "login with the new password");
}

void testPins() {
    vector<Account> accounts;
    int ali = addCustomer(accounts, "ali_k", "Ali Khan", "garden42x");
    string event;
    check(checkPin(accounts[ali], "2580", event) == "" && event == "PIN_OK", "right PIN accepted");
    check(checkPin(accounts[ali], "9999", event).find("2 tries left") != string::npos, "wrong PIN: 2 tries left");
    check(checkPin(accounts[ali], "2580", event) == "" && accounts[ali].failedPins == 0,
          "a right PIN resets the count");
    checkPin(accounts[ali], "9999", event);
    checkPin(accounts[ali], "9999", event);
    checkPin(accounts[ali], "9999", event);
    check(accounts[ali].locked && event == "PIN_LOCKED", "3 wrong PINs lock the account");
    check(checkPin(accounts[ali], "2580", event) != "", "a locked account refuses even the right PIN");
    unlockAccount(accounts, accounts[ali].accountNumber);
    check(setPin(accounts[ali], "1234") != "", "setPin refuses a weak PIN");
    check(setPin(accounts[ali], "7391") == "" && checkPin(accounts[ali], "7391", event) == "",
          "setPin changes the PIN");
}

void testLoginSecondStep() {
    string code = makeOtp();
    check(code.size() == 6 && isDigitsOnly(code), "a one-time code has 6 digits");

    OtpState otp;
    otp.code = "482913";
    otp.sentAt = 1000;
    otp.triesLeft = MAX_OTP_TRIES;
    check(checkOtpCode(otp, "111111", 1010) == "Wrong code. 2 tries left.", "wrong code: 2 tries left");
    check(checkOtpCode(otp, "482913", 1020) == "", "right code accepted");
    check(checkOtpCode(otp, "482913", 1030) != "", "a code works only once");

    otp.triesLeft = MAX_OTP_TRIES;
    check(checkOtpCode(otp, "482913", 1000 + OTP_VALID_SECONDS + 1).find("expired") != string::npos &&
          otp.triesLeft == 0, "a code expires after 2 minutes");

    otp.triesLeft = MAX_OTP_TRIES;
    otp.sentAt = 2000;
    checkOtpCode(otp, "000001", 2001);
    checkOtpCode(otp, "000002", 2002);
    check(checkOtpCode(otp, "000003", 2003).find("3 times") != string::npos && otp.triesLeft == 0,
          "3 wrong codes end the attempt");

    vector<Account> accounts;
    int ali = addCustomer(accounts, "ali_k", "Ali Khan", "garden42x");
    int boss = addAdmin(accounts, "boss", "Bank Admin", "admin2024x");
    string event;
    check(failSecondStep(accounts[ali], event) == "" && event == "OTP_FAILED" && accounts[ali].failedLogins == 1,
          "a failed code counts as a failed login");
    int index = -1;
    login(accounts, "ali_k", "wrong1234", index, event);
    check(failSecondStep(accounts[ali], event) != "" && event == "ACCOUNT_LOCKED" && accounts[ali].locked,
          "failed codes and wrong passwords together lock the account");
    failSecondStep(accounts[boss], event);
    failSecondStep(accounts[boss], event);
    failSecondStep(accounts[boss], event);
    check(!accounts[boss].locked, "the officer account is never locked");

    unlockAccount(accounts, accounts[ali].accountNumber);
    string previous = "x";
    int wrongTries = -1;
    completeLogin(accounts[ali], previous, wrongTries);
    check(previous == "" && wrongTries == 0 && accounts[ali].lastLogin != "", "first login is remembered");
    login(accounts, "ali_k", "wrong1234", index, event);
    login(accounts, "ali_k", "garden42x", index, event);
    check(event == "PASSWORD_OK" && accounts[ali].failedLogins == 1,
          "a right password alone does not finish the login");
    string first = accounts[ali].lastLogin;
    completeLogin(accounts[ali], previous, wrongTries);
    check(previous == first && wrongTries == 1 && accounts[ali].failedLogins == 0,
          "the next login shows the last login and 1 failed attempt");

    check(blockAccountByCustomer(accounts[ali]) == "" && accounts[ali].locked, "a customer can block their own account");
    check(blockAccountByCustomer(accounts[ali]) != "", "blocking twice says it is already locked");

    check(!isSessionExpired(SESSION_TIMEOUT_SECONDS) && isSessionExpired(SESSION_TIMEOUT_SECONDS + 1),
          "a session ends after 5 minutes without an answer");

    vector<string> lines = wrapText("one two three", 7);
    check(lines.size() == 2 && lines[0] == "one two" && lines[1] == "three", "wrapText breaks between words");
}

void testMoneyMoves() {
    vector<Account> accounts;
    vector<Transaction> transactions;
    int ali = addCustomer(accounts, "ali_k", "Ali Khan", "garden42x");
    int sara = addCustomer(accounts, "sara_m", "Sara Malik", "river77yy");
    int admin = addAdmin(accounts, "boss", "Bank Admin", "admin2024x");
    Limits current = limitsFor("current");
    Transaction made;

    check(deposit(accounts, transactions, ali, 500000, made) == "" && accounts[ali].balance == 500000,
          "deposit Rs 5,000");
    check(deposit(accounts, transactions, ali, 0, made) != "", "deposit of zero rejected");
    check(deposit(accounts, transactions, ali, current.maxDeposit + 1, made) != "", "deposit over limit rejected");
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

void testPendingAndLimits() {
    vector<Account> accounts;
    vector<Transaction> transactions;
    int index = -1;
    createAccount(accounts, customerForm("new_one", "New Customer", "garden42x"), "customer", index);
    int other = addCustomer(accounts, "sara_m", "Sara Malik", "river77yy");
    Transaction made;

    check(deposit(accounts, transactions, index, 100000, made) == "", "a pending account can deposit");
    check(checkWithdraw(accounts, transactions, index, 1000).find("verifies your CNIC") != string::npos,
          "a pending account cannot withdraw");
    check(checkTransfer(accounts, transactions, index, accounts[other].accountNumber, 1000).find("verifies your CNIC") != string::npos,
          "a pending account cannot send money");
    check(checkReceiver(accounts, other, accounts[index].accountNumber) == "",
          "a pending account can still receive money");

    int asaan = addCustomer(accounts, "asaan_1", "Asaan Person", "garden42x", "asaan");
    Limits a = limitsFor("asaan");
    Limits c = limitsFor("current");
    check(a.maxWithdraw < c.maxWithdraw && a.maxTransfer < c.maxTransfer, "Asaan limits are lower");
    deposit(accounts, transactions, asaan, 5000000, made);                 // Rs 50,000
    check(checkWithdraw(accounts, transactions, asaan, a.maxWithdraw + 1).find("can be at most Rs 25,000.00") != string::npos,
          "Asaan withdrawal limit is Rs 25,000");
    accounts[asaan].balance = a.maxBalance - 100;                         // Re 1 below the cap
    check(checkDeposit(accounts, asaan, 1000).find("over the account limit") != string::npos,
          "Asaan balance cannot go over its limit");
}

// The check functions are what the screens use to warn early. They must
// give the same answer as the real action, and never change anything.
void testChecks() {
    vector<Account> accounts;
    vector<Transaction> transactions;
    int admin = addAdmin(accounts, "boss", "Bank Admin", "admin2024x");
    check(!hasCustomers(accounts), "a bank with only an admin has no customers");
    int ali = addCustomer(accounts, "ali_k", "Ali Khan", "garden42x");
    int sara = addCustomer(accounts, "sara_m", "Sara Malik", "river77yy");
    check(hasCustomers(accounts), "hasCustomers after a customer opens an account");

    Transaction made;
    deposit(accounts, transactions, ali, 300000, made);          // Rs 3,000
    size_t before = transactions.size();
    Paisa balance = accounts[ali].balance;

    check(checkWithdraw(accounts, transactions, ali, 100000) == "", "checkWithdraw allows Rs 1,000");
    check(checkWithdraw(accounts, transactions, ali, 400000).find("Not enough balance") == 0,
          "checkWithdraw explains a low balance");
    check(checkWithdraw(accounts, transactions, ali, limitsFor("current").maxWithdraw + 1).find("can be at most") != string::npos,
          "checkWithdraw explains the limit");
    check(checkDeposit(accounts, admin, 100) != "", "checkDeposit refuses the admin account");

    int saraNumber = accounts[sara].accountNumber;
    check(checkReceiver(accounts, ali, saraNumber) == "", "checkReceiver accepts another customer");
    check(checkReceiver(accounts, ali, accounts[ali].accountNumber) != "", "checkReceiver refuses yourself");
    check(checkReceiver(accounts, ali, 999999).find("not found") != string::npos,
          "checkReceiver refuses a missing account");
    check(checkTransfer(accounts, transactions, ali, saraNumber, 100000) == "", "checkTransfer allows Rs 1,000");
    check(checkTransfer(accounts, transactions, ali, saraNumber, 400000) != "", "checkTransfer refuses more than the balance");

    check(accounts[ali].balance == balance && transactions.size() == before,
          "checks never change balances or records");
}

void testDailyLimits() {
    vector<Account> accounts;
    vector<Transaction> transactions;
    int ali = addCustomer(accounts, "ali_k", "Ali Khan", "garden42x");
    int sara = addCustomer(accounts, "sara_m", "Sara Malik", "river77yy", "asaan");
    check(accounts[ali].dailyLimit == limitsFor("current").defaultDaily &&
          accounts[sara].dailyLimit == limitsFor("asaan").defaultDaily, "new accounts get the default daily limit");

    Transaction made;
    deposit(accounts, transactions, ali, 1000000, made);                   // Rs 10,000
    string today = currentDateTime().substr(0, 10);
    check(spentOn(transactions, accounts[ali].accountNumber, today) == 0, "deposits do not count as money out");

    bool later = false;
    check(changeDailyLimit(accounts[ali], 300000, 1000, later) == "" && !later && accounts[ali].dailyLimit == 300000,
          "lowering the daily limit works at once");
    withdraw(accounts, transactions, ali, 100000, made);                    // Rs 1,000
    transfer(accounts, transactions, ali, accounts[sara].accountNumber, 150000, made);   // Rs 1,500
    check(spentOn(transactions, accounts[ali].accountNumber, today) == 250000,
          "withdrawals and transfers sent count as money out");
    check(dailyLeft(accounts, transactions, ali) == 50000, "Rs 500 left of a Rs 3,000 daily limit");
    check(checkWithdraw(accounts, transactions, ali, 50001).find("over your daily limit") != string::npos,
          "a withdrawal over what is left today is refused");
    check(checkTransfer(accounts, transactions, ali, accounts[sara].accountNumber, 50001)
              .find("You can still take out Rs 500.00 today") != string::npos,
          "the message says how much is left today");
    check(checkWithdraw(accounts, transactions, ali, 50000) == "", "exactly what is left is allowed");

    check(changeDailyLimit(accounts[ali], 1000000, 5000, later) == "" && later &&
          accounts[ali].dailyLimit == 300000 && accounts[ali].pendingLimit == 1000000,
          "raising the daily limit waits");
    check(!applyPendingLimit(accounts[ali], 5000 + LIMIT_RAISE_WAIT_SECONDS - 1) && accounts[ali].dailyLimit == 300000,
          "the raise has not started before 2 hours");
    check(applyPendingLimit(accounts[ali], 5000 + LIMIT_RAISE_WAIT_SECONDS) && accounts[ali].dailyLimit == 1000000 &&
          accounts[ali].pendingLimit == 0, "the raise starts after 2 hours");

    changeDailyLimit(accounts[ali], 2000000, 9000, later);
    changeDailyLimit(accounts[ali], 500000, 9001, later);
    check(accounts[ali].dailyLimit == 500000 && accounts[ali].pendingLimit == 0,
          "lowering cancels a raise that was still waiting");
    check(changeDailyLimit(accounts[ali], limitsFor("current").maxDaily + 1, 9002, later) != "",
          "a daily limit above the account's maximum is refused");
    check(changeDailyLimit(accounts[sara], limitsFor("asaan").maxDaily + 1, 9003, later) != "",
          "an Asaan account has a lower maximum daily limit");
}

void testPayees() {
    vector<Account> accounts;
    vector<Beneficiary> payees;
    int ali = addCustomer(accounts, "ali_k", "Ali Khan", "garden42x");
    int sara = addCustomer(accounts, "sara_m", "Sara Malik", "river77yy");
    int boss = addAdmin(accounts, "boss", "Bank Admin", "admin2024x");
    int aliNumber = accounts[ali].accountNumber;
    int saraNumber = accounts[sara].accountNumber;

    check(checkNickname("S") != "" && checkNickname("Sara|x") != "" && checkNickname("Sara") == "",
          "payee nicknames: 2-20 normal characters");
    check(addPayee(accounts, payees, ali, aliNumber, "Me") != "", "you cannot save yourself as a payee");
    check(addPayee(accounts, payees, ali, 999999, "Nobody") != "", "a missing account cannot be a payee");
    check(addPayee(accounts, payees, ali, accounts[boss].accountNumber, "Boss") != "",
          "an officer account cannot be a payee");
    check(addPayee(accounts, payees, ali, saraNumber, "Sara") == "" && payees.size() == 1, "adding a payee works");
    check(addPayee(accounts, payees, ali, saraNumber, "Sara again").find("already in your payees") != string::npos,
          "the same payee cannot be saved twice");
    check(findPayee(payees, aliNumber, saraNumber) == 0 && findPayee(payees, saraNumber, aliNumber) == -1,
          "payees belong to the person who saved them");
    check(payeesOf(payees, aliNumber).size() == 1 && payeesOf(payees, saraNumber).empty(), "payeesOf lists only your own");

    for (int i = 0; i < MAX_PAYEES + 1; i++) {
        AccountForm form = customerForm("extra_" + to_string(i), "Extra Person", "garden42x");
        int index = -1;
        createAccount(accounts, form, "customer", index);
        addPayee(accounts, payees, ali, accounts[index].accountNumber, "Extra " + to_string(i));
    }
    check((int)payeesOf(payees, aliNumber).size() == MAX_PAYEES, "no more than 20 payees");

    check(removePayee(payees, aliNumber, saraNumber) == "" && findPayee(payees, aliNumber, saraNumber) == -1,
          "removing a payee works");
    check(removePayee(payees, aliNumber, saraNumber) != "", "removing a payee that is not saved is refused");
}

void testAlerts() {
    vector<Alert> alerts;
    addAlert(alerts, 100002, "Rs 5,000.00 deposited.");
    addAlert(alerts, 100002, "Login | with a bar");
    addAlert(alerts, 100003, "Rs 1,500.00 received.");
    check(unreadAlerts(alerts, 100002) == 2 && unreadAlerts(alerts, 100003) == 1, "unread alerts are counted per account");
    check(alerts[1].message.find('|') == string::npos, "the | sign never reaches the data file");
    vector<Alert> mine = latestAlerts(alerts, 100002, 1);
    check(mine.size() == 1 && mine[0].message.find("Login") == 0, "latestAlerts gives the newest ones");
    markAlertsRead(alerts, 100002);
    check(unreadAlerts(alerts, 100002) == 0 && unreadAlerts(alerts, 100003) == 1, "reading alerts marks only your own");
}

void testFraudRules() {
    vector<Account> accounts;
    int ali = addCustomer(accounts, "ali_k", "Ali Khan", "garden42x");
    long long now = 1000000;
    Beneficiary payee;
    payee.ownerAccount = accounts[ali].accountNumber;
    payee.payeeAccount = 999999;
    payee.nickname = "Sara";
    payee.addedAt = "";

    payee.addedAtSeconds = now - 2 * 24 * 60 * 60;          // saved 2 days ago
    check(fraudReason(accounts[ali], payee, 1000000, now) == "", "Rs 10,000 to an old payee goes at once");
    check(fraudReason(accounts[ali], payee, FRAUD_LARGE_AMOUNT, now).find("Large transfer") == 0,
          "Rs 50,000 or more is held");

    payee.addedAtSeconds = now - 60;                         // saved a minute ago
    check(fraudReason(accounts[ali], payee, FRAUD_NEW_PAYEE_AMOUNT - 1, now) == "",
          "a small amount to a new payee goes at once");
    check(fraudReason(accounts[ali], payee, FRAUD_NEW_PAYEE_AMOUNT, now).find("New payee") == 0,
          "Rs 10,000 or more to a payee added in the last 24 hours is held");

    payee.addedAtSeconds = 0;                                // payee from an older version: not new
    check(fraudReason(accounts[ali], payee, 2000000, now) == "", "payees without a time stamp count as old");

    accounts[ali].passwordChangedAt = now - 60;
    check(fraudReason(accounts[ali], payee, 100, now).find("password was changed") != string::npos,
          "any transfer within 2 hours of a password change is held");
    check(fraudReason(accounts[ali], payee, 100, now + FRAUD_NEW_PASSWORD_SECONDS) == "",
          "after 2 hours the password rule no longer applies");
}

void testHoldsAndMakerChecker() {
    BankData bank;
    int ali = addCustomer(bank.accounts, "ali_k", "Ali Khan", "garden42x");
    int sara = addCustomer(bank.accounts, "sara_m", "Sara Malik", "river77yy");
    int officer = addStaff(bank.accounts, "officer1", "Bank Officer", "officer2024x", "officer");
    int manager = addStaff(bank.accounts, "manager1", "Branch Manager", "manager2024x", "manager");
    int aliNumber = bank.accounts[ali].accountNumber;
    int saraNumber = bank.accounts[sara].accountNumber;
    check(hasRole(bank.accounts, "officer") && hasRole(bank.accounts, "manager") &&
          !isStaff(bank.accounts[ali]), "officer and manager roles");
    check(aliNumber == 100001 && saraNumber == 100002 && bank.accounts[officer].accountNumber == 900001 &&
          bank.accounts[manager].accountNumber == 900002, "customers number from 100001, staff from 900001");
    int third = addCustomer(bank.accounts, "zara_q", "Zara Qureshi", "lantern55x");
    check(bank.accounts[third].accountNumber == 100003, "staff numbers do not use up customer numbers");

    Transaction made;
    deposit(bank.accounts, bank.transactions, ali, 2000000, made);            // Rs 20,000
    int heldId = 0;
    check(holdTransfer(bank, ali, saraNumber, 1200000, "test", heldId) == "" &&
          bank.accounts[ali].balance == 2000000 && bank.accounts[ali].heldAmount == 1200000,
          "a held transfer moves nothing but sets the money aside");
    check(availableBalance(bank.accounts[ali]) == 800000, "available balance leaves out money on hold");
    check(checkWithdraw(bank.accounts, bank.transactions, ali, 900000).find("on hold") != string::npos,
          "money on hold cannot be spent again");
    check(dailyLeft(bank.accounts, bank.transactions, ali) == bank.accounts[ali].dailyLimit - 1200000,
          "money on hold counts against the daily limit");

    int approvalId = 0;
    check(recommendRelease(bank, heldId, "officer1", approvalId) == "" &&
          bank.held[findHeld(bank.held, heldId)].status == "RECOMMENDED", "the officer asks the manager");
    check(decideApproval(bank, approvalId, "officer1", true, made).find("maker-checker") != string::npos,
          "the person who asked cannot approve (maker-checker)");
    check(decideApproval(bank, approvalId, "manager1", true, made) == "" &&
          bank.accounts[ali].balance == 800000 && bank.accounts[sara].balance == 1200000 &&
          bank.accounts[ali].heldAmount == 0, "the manager releases it and the money moves");
    check(bank.held[findHeld(bank.held, heldId)].status == "RELEASED" && made.type == "TRANSFER_OUT",
          "the released transfer is recorded");
    check(decideApproval(bank, approvalId, "manager1", true, made) != "", "a request cannot be decided twice");

    holdTransfer(bank, ali, saraNumber, 100000, "test", heldId);
    check(rejectHeld(bank, heldId, "officer1") == "" && bank.accounts[ali].heldAmount == 0 &&
          bank.accounts[ali].balance == 800000, "a stopped transfer gives the money back");

    holdTransfer(bank, ali, saraNumber, 100000, "test", heldId);
    recommendRelease(bank, heldId, "officer1", approvalId);
    bank.accounts[ali].locked = true;                       // the customer blocked the account meanwhile
    check(decideApproval(bank, approvalId, "manager1", true, made).find("stopped") != string::npos &&
          bank.accounts[ali].balance == 800000 && bank.accounts[ali].heldAmount == 0,
          "a held transfer from a locked account is not sent");
    bank.accounts[ali].locked = false;

    bank.accounts[sara].locked = true;
    check(requestApproval(bank, "UNLOCK", saraNumber, "Customer came with CNIC", "officer1", approvalId) == "",
          "the officer asks to unlock an account");
    int again = 0;
    check(requestApproval(bank, "UNLOCK", saraNumber, "Again", "officer1", again) != "",
          "the same request cannot wait twice");
    check(decideApproval(bank, approvalId, "manager1", false, made) == "" && bank.accounts[sara].locked,
          "a rejected unlock keeps the account locked");
    requestApproval(bank, "UNLOCK", saraNumber, "Customer came with CNIC", "officer1", approvalId);
    check(decideApproval(bank, approvalId, "manager1", true, made) == "" && !bank.accounts[sara].locked,
          "an approved unlock opens the account");
    check(waitingApprovals(bank.approvals).empty(), "nothing is left waiting");
    (void)aliNumber;
}

void testDevicesAndBlocking() {
    vector<Account> accounts;
    vector<Transaction> transactions;
    int ali = addCustomer(accounts, "ali_k", "Ali Khan", "garden42x");
    addStaff(accounts, "officer1", "Bank Officer", "officer2024x", "officer");
    bool newDevice = true;
    registerDevice(accounts[ali], "DEV-AAAAAA", 1000, newDevice);
    check(!newDevice && accounts[ali].coolingUntil == 0, "the first device needs no cooling-off");
    registerDevice(accounts[ali], "DEV-AAAAAA", 1500, newDevice);
    check(!newDevice, "the same device is not new");
    registerDevice(accounts[ali], "DEV-BBBBBB", 2000, newDevice);
    check(newDevice && accounts[ali].coolingUntil == 2000 + DEVICE_COOLING_SECONDS && accounts[ali].deviceId == "DEV-BBBBBB",
          "a new device starts a 2-hour cooling-off");

    Transaction made;
    deposit(accounts, transactions, ali, 100000, made);
    accounts[ali].coolingUntil = (long long)time(0) + 1000;
    check(checkWithdraw(accounts, transactions, ali, 100).find("new device") != string::npos,
          "no money out during the cooling-off");
    accounts[ali].coolingUntil = 0;
    check(checkWithdraw(accounts, transactions, ali, 100) == "", "money out works again after it");

    string cnic = accounts[ali].cnic;
    int index = -1;
    check(!blockByDetails(accounts, "ali_k", cnic, "16-08-2001", index) && !accounts[ali].locked,
          "a wrong date of birth does not block");
    check(!blockByDetails(accounts, "officer1", cnic, "15-08-2001", index), "staff accounts cannot be blocked this way");
    check(!blockByDetails(accounts, "nobody", cnic, "15-08-2001", index), "an unknown username blocks nothing");
    check(blockByDetails(accounts, "ALI_K", cnic, "15/08/2001", index) && accounts[ali].locked && index == ali,
          "username, CNIC and date of birth block the account");
    string clean;
    check(tidyDate("1/1/2000", clean) == false && tidyDate("01/01/2000", clean) && clean == "01-01-2000",
          "tidyDate accepts DD/MM/YYYY and DD-MM-YYYY");
}

void testComplaints() {
    vector<Complaint> complaints;
    int ticket = 0;
    check(complaintCategory(2) == "Money taken without my permission" && complaintCategory(5) == "",
          "complaint categories");
    check(fileComplaint(complaints, 100002, "", "My transfer did not arrive.", ticket) != "", "a category is needed");
    check(fileComplaint(complaints, 100002, complaintCategory(1), "Short", ticket) != "", "a description is needed");
    check(fileComplaint(complaints, 100002, complaintCategory(1), "My transfer did not arrive.", ticket) == "" &&
          ticket == 1, "a complaint gets ticket 1");
    fileComplaint(complaints, 100003, complaintCategory(3), "I cannot log in since today.", ticket);
    check(ticket == 2 && complaintsOf(complaints, 100002).size() == 1 && openComplaints(complaints).size() == 2,
          "complaints are listed per customer");
    check(closeComplaint(complaints, 1, "Ok", "officer1") != "", "a reply is needed to close a complaint");
    check(closeComplaint(complaints, 1, "We found it and fixed it.", "officer1") == "" &&
          complaints[0].status == "CLOSED" && openComplaints(complaints).size() == 1, "a complaint is closed with a reply");
    check(closeComplaint(complaints, 1, "Again we fixed it.", "officer1") != "", "a closed complaint stays closed");
}

// Official test vectors from the SHA-256 standard (FIPS 180-4 examples) and
// other widely published values. If any of these fail, the hash is wrong.
void testSha256() {
    check(sha256Hex("") == "e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855",
          "SHA-256 of the empty text");
    check(sha256Hex("abc") == "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad",
          "SHA-256 of \"abc\" (FIPS 180-4 example)");
    check(sha256Hex("abcdbcdecdefdefgefghfghighijhijkijkljklmklmnlmnomnopnopq") ==
          "248d6a61d20638b8e5c026930c3e6039a33ce45964ff2167f6ecedd419db06c1",
          "SHA-256 of the 448-bit message (two blocks)");
    check(sha256Hex("abcdefghbcdefghicdefghijdefghijkefghijklfghijklmghijklmnhijklmnoijklmnopjklmnopqklmnopqrlmnopqrsmnopqrstnopqrstu") ==
          "cf5b16a778af8380036ce59e7b0492370b249b11e8f07a51afac45037afee9d1",
          "SHA-256 of the 896-bit message");
    check(sha256Hex("The quick brown fox jumps over the lazy dog") ==
          "d7a8fbb307d7809469ca9abcb0082e4f8d5651e46d3cdb762d02d0bf37c9e592",
          "SHA-256 of the quick brown fox");
    check(sha256Hex(string(1000000, 'a')) == "cdc76e5c9914fb9281a1c7e284d73e67f1809a48a497200e046d39ccc7112cd0",
          "SHA-256 of one million letters a");
    check(sha256Hex("abd") != sha256Hex("abc"), "one changed letter changes the whole hash");
    check(sha256Raw("abc").size() == 32 && sha256Hex("abc").size() == 64, "32 bytes, 64 hex characters");
}

void testPasswordUpgrade() {
    string salt = "0123456789abcdef";
    string hash = hashPassword("bank1234", salt);
    check(hash.rfind("sha256$", 0) == 0 && hash.size() == 7 + 64 && !needsRehash(hash),
          "passwords are now stored as salted SHA-256");
    check(!passwordMatches("bank1234", salt, ""), "an empty stored hash never matches");

    string old = legacyHash("bank1234", salt);
    check(needsRehash(old) && passwordMatches("bank1234", salt, old) && !passwordMatches("bank1235", salt, old),
          "hashes from older versions still work");

    vector<Account> accounts;
    int ali = addCustomer(accounts, "ali_k", "Ali Khan", "garden42x");
    accounts[ali].passwordHash = legacyHash("garden42x", accounts[ali].salt);   // as if from an old data file
    accounts[ali].pinHash = legacyHash("2580", accounts[ali].pinSalt);
    int index = -1;
    string event;
    check(login(accounts, "ali_k", "garden42x", index, event) == "" && !needsRehash(accounts[ali].passwordHash),
          "an old password hash is replaced with SHA-256 at login");
    check(login(accounts, "ali_k", "garden42x", index, event) == "", "the upgraded password still works");
    check(checkPin(accounts[ali], "2580", event) == "" && !needsRehash(accounts[ali].pinHash),
          "an old PIN hash is replaced when the PIN is used");
    check(checkPin(accounts[ali], "2580", event) == "", "the upgraded PIN still works");
}

void testSealedLog() {
    vector<string> lines;
    string seal = FIRST_SEAL;
    string contents[3] = {"2026-11-30 10:00:00 | LOGIN_OK | ali_k",
                          "2026-11-30 10:01:00 | DEPOSIT receipt=000001 | ali_k",
                          "2026-11-30 10:02:00 | LOGOUT | ali_k"};
    for (int i = 0; i < 3; i++) {
        seal = sealOf(seal, contents[i]);
        lines.push_back(contents[i] + " | " + seal);
    }
    int sealed = 0, older = 0;
    check(checkLogLines(lines, true, seal, 3, sealed, older) == "" && sealed == 3 && older == 0,
          "an untouched log passes the seal check");

    vector<string> edited = lines;
    edited[1] = "2026-11-30 10:01:00 | DEPOSIT receipt=000009 | ali_k" + lines[1].substr(lines[1].rfind(" | "));
    check(checkLogLines(edited, true, seal, 3, sealed, older).find("Line 2 was changed") == 0,
          "an edited line is caught");

    vector<string> removed = lines;
    removed.erase(removed.begin() + 1);
    check(checkLogLines(removed, true, seal, 3, sealed, older).find("Line 2 was changed") == 0,
          "a removed line is caught by the next line's seal");

    vector<string> cut = lines;
    cut.pop_back();
    check(checkLogLines(cut, true, seal, 3, sealed, older).find("end of the log") != string::npos,
          "a removed last line is caught by the separate seal file");

    vector<string> withOld = lines;
    withOld.insert(withOld.begin(), "2026-11-01 09:00:00 | LOGIN_OK | ali_k");
    check(checkLogLines(withOld, true, seal, 3, sealed, older) == "" && older == 1,
          "older lines without seals are allowed at the top");

    vector<string> added = lines;
    added.insert(added.begin() + 2, "2026-11-30 10:01:30 | LOGIN_OK | thief");
    check(checkLogLines(added, true, seal, 3, sealed, older).find("has no seal") != string::npos,
          "a line added by hand is caught");
}

void testStatements() {
    check(dayFromDate("15-08-2001") == "2001-08-15" && dayFromDate("31-02-2001") == "" &&
          dateFromDay("2001-08-15") == "15-08-2001", "dates for statements");

    vector<Account> accounts;
    int ali = addCustomer(accounts, "ali_k", "Ali Khan", "garden42x");
    int number = accounts[ali].accountNumber;
    vector<Transaction> list;
    Transaction t;
    t.otherAccount = 0;
    t.id = 1; t.accountNumber = number; t.type = "DEPOSIT"; t.amount = 100000; t.balanceAfter = 100000;
    t.dateTime = "2026-11-01 09:00:00"; list.push_back(t);
    t.id = 2; t.type = "WITHDRAW"; t.amount = 20000; t.balanceAfter = 80000;
    t.dateTime = "2026-11-10 09:00:00"; list.push_back(t);
    t.id = 3; t.accountNumber = 100099; t.type = "DEPOSIT"; t.amount = 999900; t.balanceAfter = 999900;
    t.dateTime = "2026-11-12 09:00:00"; list.push_back(t);          // someone else's
    t.id = 4; t.accountNumber = number; t.type = "TRANSFER_IN"; t.amount = 5000; t.balanceAfter = 85000;
    t.otherAccount = 100099; t.dateTime = "2026-11-20 09:00:00"; list.push_back(t);
    t.id = 5; t.type = "DEPOSIT"; t.amount = 1000; t.balanceAfter = 86000; t.otherAccount = 0;
    t.dateTime = "2026-12-01 09:00:00"; list.push_back(t);

    check(transactionsBetween(list, number, "2026-11-05", "2026-11-30").size() == 2,
          "only this account's transactions inside the dates");
    check(balanceBefore(list, number, "2026-11-05") == 100000 && balanceBefore(list, number, "2026-10-01") == 0,
          "opening balance is the balance before the first day");
    string text = buildStatement(accounts[ali], list, "2026-11-05", "2026-11-30");
    check(text.find("Opening balance : Rs 1,000.00") != string::npos &&
          text.find("Total money in  : Rs 50.00") != string::npos &&
          text.find("Total money out : Rs 200.00") != string::npos &&
          text.find("Closing balance : Rs 850.00") != string::npos &&
          text.find("Transactions    : 2") != string::npos, "statement totals and balances add up");
    check(text.find("DEMO ONLY") != string::npos && text.find(to_string(number)) == string::npos,
          "the statement says it is a demo and masks the account number");
    check(buildStatement(accounts[ali], list, "2026-10-01", "2026-10-31").find("No transactions in this period.") !=
          string::npos, "an empty period says so");
    check(statementFileName(number, "2026-11-01", "2026-11-30") ==
          "statements/statement_" + to_string(number) + "_2026-11-01_2026-11-30.txt", "statement file name");
}

void testReceipts() {
    vector<Account> accounts;
    vector<Transaction> transactions;
    int ali = addCustomer(accounts, "ali_k", "Ali Khan", "garden42x");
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
    testIdentityChecks();
    testPinRules();
    testOpeningAccounts();
    testLogin();
    testPins();
    testLoginSecondStep();
    testMoneyMoves();
    testPendingAndLimits();
    testChecks();
    testDailyLimits();
    testPayees();
    testAlerts();
    testFraudRules();
    testHoldsAndMakerChecker();
    testDevicesAndBlocking();
    testComplaints();
    testReceipts();
    testSha256();
    testPasswordUpgrade();
    testSealedLog();
    testStatements();

    cout << "\n" << passed << " passed, " << failed << " failed\n";
    return failed == 0 ? 0 : 1;
}
