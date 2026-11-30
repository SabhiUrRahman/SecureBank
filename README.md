# SecureBank

A console bank system in C++, written with first-semester tools only: `struct`, functions, loops, `string`, `vector` and file handling. No outside libraries.

It works the way people expect a Pakistani bank to work: you open an account with your CNIC, date of birth and a mobile number confirmed by a one-time code, a bank officer checks your identity before money can leave the account, logging in needs your password and a code sent by SMS, money can only be sent to saved payees, a daily limit caps what can leave the account, every withdrawal or transfer needs your 4-digit transaction PIN, and an alert follows every login, transaction and setting change. Behind the counter, an officer and a manager run the branch: risky transfers wait for both of them (maker-checker), and complaints get ticket numbers. Every transaction gives a receipt that can be checked later. Along the way it shows the security ideas real banking apps use.

> **Learning project and simulation.** No real money, no real bank, no real personal data. Read [docs/SAFETY.md](docs/SAFETY.md) for the rules this project follows (PECA 2016, the "bank" name rule, SBP licensing) and [docs/PLAN.md](docs/PLAN.md) for how it grows, phase by phase.

## How it works for a customer

```
Main menu ── Log in ──> wrong details? ──> 1. Try again
    │                                       2. I don't have an account yet: open one
    │                                       3. Back to main menu
    └── Open a new account (7 steps)
           1 full name  2 CNIC  3 date of birth (18+)  4 mobile number (confirmed with a code)
           5 account type (Asaan or Current)  6 username + password  7 transaction PIN
           -> check your details -> accept the terms
           -> account number + IBAN, identity check: pending
           -> logged in straight away -> "Make your first deposit now?"
```

- **Identity check, like a real Asaan account:** a new account can take deposits and receive transfers at once, but **withdrawals and transfers open only after a bank officer verifies the CNIC**. The screens say so before asking for anything.
- **Account types:** Asaan account (everyday, lower limits) or Current account (higher limits).

  | | Asaan account | Current account |
  |---|---|---|
  | One withdrawal | up to Rs 25,000 | up to Rs 50,000 |
  | One transfer | up to Rs 50,000 | up to Rs 100,000 |
  | One deposit | up to Rs 100,000 | up to Rs 500,000 |
  | Highest balance | Rs 1,000,000 | Rs 1,000,000,000 |

  These are our own numbers for the simulation, not any real bank's.
- **Two-step login:** after the password, a 6-digit one-time code is sent by "SMS" (drawn on screen as a simulated phone). It works once, for 2 minutes, with 3 tries. A failed or cancelled code counts like a wrong password.
- **Last login:** every login shows when you last logged in and how many failed attempts happened since then. If it was not you, **Block my account** locks it at once until an officer checks your CNIC.
- **Automatic logout:** after 5 minutes without an answer, the session ends and nothing is moved.
- **Transaction PIN:** money leaves the account only after the 4-digit PIN. Three wrong PINs in a row lock the account.
- **Payees:** money can only be sent to a saved payee. Adding one shows the account holder's masked name, asks for a nickname and a one-time code, and sends an alert. Up to 20 payees; the same account cannot be saved twice.
- **Daily limit:** the most that can leave the account in one day (withdrawals and transfers). New accounts start at Rs 50,000 (Asaan) or Rs 200,000 (Current), up to Rs 100,000 or Rs 500,000. Lowering it works at once; raising it needs a one-time code and starts only after **2 hours**, so someone who got into the account cannot raise it and empty the account.
- **Alerts:** every login, deposit, withdrawal, transfer (sent and received), payee change, limit change, password or PIN change, lock and unlock leaves an alert, like the SMS banks must send. The menu shows how many are new.
- **Settings and security** groups the daily limit, password, PIN and "Block my account" in one place.
- **New device, 2-hour cooling-off:** logging in on a different phone sends an alert, and no money can leave the account for 2 hours (the same idea SBP asks banks to use). The main menu has **Switch to another phone (simulation)** to try it.
- **Fraud hold:** a transfer that matches a fraud rule is not sent at once. Rules: Rs 10,000 or more to a payee added in the last 24 hours, Rs 50,000 or more to anyone, or any transfer within 2 hours of a password change. The amount is set aside ("on hold"), the customer gets an alert, an officer calls the customer, and a manager makes the final decision.
- **Statements:** a mini statement of the last 10 transactions, or a statement for any dates (opening balance, every transaction, money in, money out, closing balance), which can be saved as a file in `statements/`.
- **Help and complaints:** report a problem (wrong transaction, money taken without permission, login problem, something else) and get a ticket number; the officer's reply arrives in the complaint list and as an alert.
- **Block an account (lost phone)** from the main menu, without logging in: username, CNIC and date of birth. The answer is the same whether or not they match, so it cannot be used to find out who has an account.
- **A typo never throws you back to the menu.** A wrong CNIC, date, mobile number, amount or account number is asked again, with an example of the right format. Typing `0` cancels.
- **Money never moves without a check.** A transfer goes to a saved payee, checks the amount against your balance, the limit per transfer and what is left of today's limit, asks "Send Rs 1,500.00 to Sara (\*\*0003)?", and then asks for your PIN.
- Every deposit, withdrawal and transfer gives a receipt, printed and saved in `receipts/`.
- **Account details** shows the account number, IBAN, account type, identity status, masked mobile number, balance and limits.

**Bank staff**, both created on the first run:
- **Officer:** verify new customers (identity check), check held transfers (call the customer, then ask the manager to release, or stop the transfer), ask for a locked account to be unlocked, answer complaints, see all accounts and the activity log.
- **Manager:** approve or reject what an officer asked for (release a held transfer, unlock an account), total money in the bank, all accounts, activity log.
- **Maker-checker:** the person who asks can never be the person who approves, so no single staff member can move held money or open a locked account.

**Anyone:** verify a receipt. SecureBank compares the receipt file with its own records and says exactly which field was changed.

A full sample session (made-up people) is in [docs/sample-session.txt](docs/sample-session.txt).

## Security ideas in the code

| Idea | Where | Why it matters |
|---|---|---|
| Only practice CNIC numbers starting with `00000` are accepted | `kyc.cpp`, `config.h` | Real CNICs never start with 0, so no real person's CNIC can ever be stored |
| One account per CNIC, age 18+, real calendar dates (leap years) | `kyc.cpp`, `auth.cpp` | The same checks a bank does when you open an account |
| IBAN with real check digits (mod 97), bank code `DEMO` | `kyc.cpp` | A typo in an IBAN is caught; `DEMO` is no real bank's code |
| Money out blocked until an officer verifies the CNIC | `bank.cpp`, `screens.cpp` | Like Asaan accounts before NADRA verification |
| Passwords and PINs are never stored, only salted SHA-256 hashes, repeated 5,000 times | `security.cpp` | If the data file leaks, the passwords and PINs do not |
| SHA-256 written from scratch and checked against the official test vectors (FIPS 180-4) | `sha256.cpp`, `tests/tests.cpp` | The hash everything else relies on is proven correct, not assumed |
| Old (pre-SHA-256) hashes are replaced at the next login or PIN use | `auth.cpp` | Stronger hashing reaches every account without asking anyone to reset |
| Random salt per user, new salt on every change | `security.cpp`, `auth.cpp` | Same password, different hash: one cracked hash does not reveal others |
| Password rules; PIN rules (no `1111`, no `1234`/`4321`) | `security.cpp` | Blocks the easiest guesses |
| Same message for "no such user" and "wrong password", and the same work for both | `auth.cpp` | An attacker cannot find out which usernames exist; people without an account are still guided to open one |
| Two-step login: password, then a one-time code that works once, for 2 minutes, with 3 tries | `auth.cpp`, `screens.cpp` | A stolen password alone is not enough |
| The mobile number is confirmed with a code when the account opens | `screens.cpp` | Codes go to a phone that really belongs to the customer |
| Codes are never written to a file or the log | `screens.cpp`, `types.h` | Reading the log does not reveal a working code |
| Last login and failed attempts shown on every login, plus "Block my account" | `auth.cpp`, `screens.cpp` | People notice when someone else used their account, and can stop it |
| Logout after 5 minutes without an answer | `ui.cpp`, `screens.cpp` | An unattended screen cannot be used to move money |
| Lock after 3 wrong passwords, 3 failed codes or 3 wrong PINs | `auth.cpp` | Stops guessing; only an officer can unlock |
| Money goes only to saved payees, and saving one needs a one-time code | `payees.cpp`, `screens.cpp` | A thief with the password cannot send money to a new account without the phone |
| Daily limit; lowering at once, raising after a 2-hour wait (and a code) | `bank.cpp` | Limits how much can be lost in one day, and gives time to notice a raise you did not ask for |
| An alert for every login, transaction and setting change; never with a password, PIN or code | `alerts.cpp`, `screens.cpp` | The customer finds out at once when something happens |
| Device binding: a new device starts a 2-hour cooling-off with no money out | `auth.cpp`, `bank.cpp` | A thief who takes over the account on another phone cannot move money at once |
| Fraud rules hold risky transfers; the amount is set aside so it cannot be spent twice | `fraud.cpp`, `review.cpp` | Account-takeover patterns (new payee + big amount, fresh password) get a human check |
| Maker-checker for releasing held money and unlocking accounts | `review.cpp` | One staff member alone cannot move money or open access |
| Block an account without logging in, with the same answer whether or not the details match | `auth.cpp`, `screens.cpp` | Someone who lost a phone can stop misuse at once, and the screen leaks nothing |
| One check function per action (`checkWithdraw`, `checkTransfer`, ...) used by the screen *and* by the action | `bank.cpp` | The screen can warn early, and no rule can be skipped |
| Limits per account type | `bank.cpp` | Limits the damage of a stolen session |
| Money stored as whole paisa (`long long`), never `double` | `types.h`, `utils.cpp` | No rounding errors |
| Strict input checks | `ui.cpp`, `kyc.cpp`, `utils.cpp` | Bad input cannot break or fake a record in the data files |
| Account numbers, CNIC, mobile numbers and names masked where possible | `utils.cpp`, `receipt.cpp`, `screens.cpp` | Shows only what the user needs |
| Activity log without passwords or PINs | `storage.cpp` | The officer can see what happened, and the log is safe to read |
| Sealed activity log: every line carries a SHA-256 of the line before it, and the last seal is kept in a separate file | `storage.cpp` | Editing, adding or removing any line is detected; the staff log screen checks it every time |
| Receipts are checked against the bank's records, and say `DEMO ONLY - NOT A REAL PAYMENT` | `receipt.cpp`, `config.h` | An edited receipt is caught, and no receipt can pass as a real payment |

## Run it in Visual Studio

1. Install Visual Studio 2026 (Community is free) with the **Desktop development with C++** workload.
2. Open `SecureBank.sln`.
3. Press **F5** (or **Ctrl+F5** to run without the debugger).
4. On the first run, create the bank officer account. Then open a customer account from the main menu, and log in as the officer to verify it.

Using Visual Studio 2022? Right-click the solution, choose **Retarget solution**, then build.

**Windows blocked `SecureBank.exe`?** On PCs with Smart App Control turned on, Windows can block new programs that are not signed, including ones you build yourself, and the decision can change from one build to the next (switching between Debug and Release sometimes helps). The code is fine; the GitHub Actions run below builds and runs it on a clean Windows machine. Turning Smart App Control off fixes it locally, but it cannot be turned back on without resetting Windows, so decide that for yourself.

### Run the tests

In Solution Explorer, right-click **SecureBank.Tests** > **Set as Startup Project**, then press **Ctrl+F5**. Every check prints `PASS` or `FAIL`, with a total at the end.

### Automatic checks on GitHub

Every push runs [`.github/workflows/build.yml`](.github/workflows/build.yml) on Windows:
1. builds the Release version (any compiler warning fails the build),
2. runs the 241 tests,
3. builds a separate **demo version** in which every one-time code is `123456`, because a script cannot read a random code from a phone (the normal build never has this, and the demo version says so on its start screen),
4. plays a full scripted session from [`tests/demo/`](tests/demo) and checks 76 lines of its output: a log-in with no account that leads to opening one; a real-looking CNIC, a short CNIC, 31 February, an under-18 date, a bad mobile number, a wrong one-time code and a weak PIN, each refused and asked again; money out blocked while the identity check is pending; a second customer with a CNIC that is already used; the officer verifying both customers; a withdrawal over the limit, a wrong PIN, then a correct withdrawal; a first transfer that leads to adding a payee (yourself refused, then the right person, a nickname and a code), an amount larger than the balance, then a correct transfer; a payee that is already saved; a statement from 01-01-2020 to today saved as a file; lowering the daily limit, a PIN change, a limit raise that waits 2 hours, and a withdrawal refused by the daily limit; the alerts inbox; a login that shows the last login and 1 failed attempt; 3 wrong passwords that lock an account; a receipt check; the officer unlocking the account; the Asaan account's lower limit; a Rs 12,000 transfer to the new payee held by the fraud rules, a complaint about it, the officer calling the customer and asking the manager, a locked account the officer asks to unlock, the officer's reply to the complaint, the manager approving the unlock and then releasing the transfer; the receiver's alert for the money; a login on another phone that blocks money out for 2 hours; a customer blocking their own account; and an account blocked from the main menu,
5. edits the amount on a receipt **and** one line of the activity log, and checks that SecureBank catches both ("NOT VALID: Amount was changed" and "Activity log seal: BROKEN. Line 3 was changed").

The demo output and receipts are kept as a download on each run.

## Project structure

The rule: **screens only talk to the user; the rules live in the logic files.**

```
SecureBank.sln            Visual Studio solution (app + tests)
src/
  main.cpp                starts the program: load data, first-run setup, main menu
  config.h                the bank's name, demo notices, practice CNIC prefix, IBAN bank code
  types.h                 Account, Transaction, AccountForm, Limits and BankData structs
  screens.cpp / .h        every screen: opening an account, log in, customer and officer menus
  ui.cpp / .h             reusable keyboard and screen helpers: showMenu, askYesNo, askAmount,
                          askNumber, askNewPassword, askNewPin, showSms, answer timer
  kyc.cpp / .h            "Know Your Customer" checks: CNIC, mobile, date of birth, IBAN, account types
  auth.cpp / .h           open an account, two-step login, one-time codes, lockout, password and PIN,
                          last login, self-block, unlock, verify
  bank.cpp / .h           limits, daily limit, check functions and money actions: deposit, withdraw, transfer
  payees.cpp / .h         saved payees: add, find, remove
  alerts.cpp / .h         the alerts inbox
  fraud.cpp / .h          fraud rules that decide when a transfer waits for staff
  review.cpp / .h         held transfers and maker-checker approvals
  complaints.cpp / .h     complaints with ticket numbers
  receipt.cpp / .h        build, save and verify receipts
  security.cpp / .h       salt, password hashing, one-time codes, session timeout, username, password and PIN rules
  sha256.cpp / .h         SHA-256 written from scratch (FIPS 180-4)
  statement.cpp / .h      statements for a date range
  storage.cpp / .h        read and write the data files, the sealed activity log
  utils.cpp / .h          text and number helpers: money format, masking, dates
tests/tests.cpp           241 checks for the logic files
tests/demo/               keyboard input for the scripted demo
docs/                     PLAN.md, SAFETY.md, sample-session.txt
.github/workflows/        the automatic build, tests and demo
data/                     accounts.txt, transactions.txt, payees.txt, alerts.txt, held_transfers.txt,
                          approvals.txt, complaints.txt, this_device.txt, activity_log.txt,
                          activity_log_seal.txt
                          (created on first run)
receipts/                 receipt_000001.txt, receipt_000002.txt, ...
statements/               saved statements
```

The data files are plain text, one record per line, with fields split by `|`. They are ignored by git, so no test data ends up in the repository. Data files from the first version still load; those accounts set a PIN the first time they need one.

To rename the bank, change `BANK_NAME` in `src/config.h`.

## Honest limits

- **The password hashing is a learning version.** SHA-256 is correct and tested, but it is a fast general hash: 5,000 rounds slow guessing down a little, while real systems use a hash made for passwords (Argon2id, bcrypt, or PBKDF2 with hundreds of thousands of rounds) from a tested library.
- **The log seal protects against editing the file, not against someone who can also rewrite every seal.** That is why the last seal is kept apart; a real bank would keep it on another server or write the log to storage that cannot be changed.
- **Hashing cannot protect a 4-digit PIN on its own:** there are only 10,000 PINs, so anyone with the data file could try them all. The PIN is protected by the lock after 3 wrong tries, which is also how real banks do it.
- **The salt comes from `rand()`**, which is predictable. Real systems use a cryptographic random source.
- **SMS is simulated.** The code appears in a phone-style box on the same screen. A real bank sends it to the phone, and only the person holding that phone can read it.
- **Session timeout works between answers.** A console program cannot interrupt someone who is typing, so the 5 minutes are measured when the next answer arrives; the late answer is ignored and the session ends.
- **The identity check is simulated.** A real bank checks the CNIC with NADRA (biometrics or Verisys); here an officer confirms it on screen.
- **The data files are not encrypted.** Anyone with access to the computer can read balances and details (not passwords or PINs).
- **One user at a time.** Two copies of the program running together could overwrite each other's changes.
- **Staff accounts do not lock and have no one-time code**, so they can never be locked out. A real bank would protect staff with hardware tokens instead.
- **The device is simulated.** The device ID is a random code kept in `data/this_device.txt`; "Switch to another phone" makes a new one for the session.
- **The fraud rules are our own simple examples.** Real banks use many more signals and scoring systems.

## Next steps

All six phases of [docs/PLAN.md](docs/PLAN.md) are done. Ideas for later: signed receipts that anyone can check without the bank's files, a password-reset flow from the registered device, interest on savings, and a version with deliberate bugs plus write-ups of each attack and fix.

## License

MIT. See [LICENSE](LICENSE).
