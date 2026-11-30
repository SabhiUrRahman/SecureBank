# SecureBank

A console bank system in C++, written with first-semester tools only: `struct`, functions, loops, `string`, `vector` and file handling. No outside libraries.

It works the way people expect a bank to work: if you have no account, you open one first; then you log in, deposit, withdraw, send money, get a receipt for every transaction, and can check later that a receipt has not been changed. On top of that, it shows the basic security ideas every real banking app needs.

> **Learning project and simulation.** No real money, no real bank, no real personal data. Read [docs/SAFETY.md](docs/SAFETY.md) for the rules this project follows (PECA 2016, the "bank" name rule, SBP licensing) and [docs/PLAN.md](docs/PLAN.md) for how it will grow to work like a Pakistani bank.

## How it works for a customer

```
Main menu ── Log in ──> wrong details? ──> 1. Try again
    │                                       2. I don't have an account yet: open one
    │                                       3. Back to main menu
    └── Open a new account
           Step 1 name  ->  Step 2 username  ->  Step 3 password (typed twice)
           -> check your details -> account number
           -> logged in straight away -> "Make your first deposit now?"
           -> customer menu
```

- **A typo never throws you back to the menu.** Wrong amount, wrong account number or a taken username: the same question is asked again. Typing `0` cancels.
- **The program explains before it refuses.** With a balance of Rs 0.00, Withdraw and Transfer say so and offer a deposit instead of asking for an amount.
- **Money never moves without a check.** A transfer shows the receiver's masked name ("Is this the right person?"), checks the amount against your balance and the limit, asks "Send Rs 1,500.00 to \*\*0003?", and then asks for your password.
- Every deposit, withdrawal and transfer gives a receipt, printed and saved in `receipts/`.

**Bank admin** (created on the first run): see all accounts, unlock locked accounts, total money in the bank, recent activity log.

**Anyone:** verify a receipt. SecureBank compares the receipt file with its own records and says exactly which field was changed.

A full sample session (made-up people) is in [docs/sample-session.txt](docs/sample-session.txt).

## Security ideas in the code

| Idea | Where | Why it matters |
|---|---|---|
| Passwords are never stored, only a salted hash | `security.cpp` | If the data file leaks, the passwords do not |
| Random salt per user, new salt on every password change | `security.cpp`, `auth.cpp` | Same password, different hash: one cracked hash does not reveal others |
| 100,000 hash rounds | `security.cpp` | Every password guess costs more time |
| Password rules (length, letter + digit, not the username) | `security.cpp` | Blocks the easiest guesses |
| Same message for "no such user" and "wrong password", and the same work for both | `auth.cpp` | An attacker cannot find out which usernames exist; people without an account are still guided to open one |
| Account locks after 3 wrong passwords | `auth.cpp` | Stops password guessing; only the admin can unlock |
| Password asked again before a transfer | `screens.cpp` | Someone at an unlocked screen cannot send money |
| One check function per action (`checkWithdraw`, `checkTransfer`, ...) used by the screen *and* by the action | `bank.cpp` | The screen can warn early, and no rule can be skipped |
| Money stored as whole paisa (`long long`), never `double` | `types.h`, `utils.cpp` | No rounding errors |
| Strict input checks (amounts, menu choices, names without `\|`) | `ui.cpp`, `utils.cpp` | Bad input cannot break or fake a record in the data files |
| Limits per deposit, withdrawal and transfer | `bank.h` | Limits the damage of a stolen session |
| Account numbers and names are masked on screens and receipts | `utils.cpp`, `receipt.cpp` | Shows only what the user needs |
| Activity log without passwords | `storage.cpp` | The admin can see what happened, and the log is safe to read |
| Receipts are checked against the bank's records, and say `DEMO ONLY - NOT A REAL PAYMENT` | `receipt.cpp`, `config.h` | An edited receipt is caught, and no receipt can pass as a real payment |

## Run it in Visual Studio

1. Install Visual Studio 2026 (Community is free) with the **Desktop development with C++** workload.
2. Open `SecureBank.sln`.
3. Press **F5** (or **Ctrl+F5** to run without the debugger).
4. On the first run, create the admin account. Then open a customer account from the main menu.

Using Visual Studio 2022? Right-click the solution, choose **Retarget solution**, then build.

**Windows blocked `SecureBank.exe`?** On PCs with Smart App Control turned on, Windows can block new programs that are not signed, including ones you build yourself, and the decision can change from one build to the next. The code is fine; the GitHub Actions run below builds and runs it on a clean Windows machine. Turning Smart App Control off fixes it locally, but it cannot be turned back on without resetting Windows, so decide that for yourself.

### Run the tests

In Solution Explorer, right-click **SecureBank.Tests** > **Set as Startup Project**, then press **Ctrl+F5**. Every check prints `PASS` or `FAIL`, with a total at the end.

### Automatic checks on GitHub

Every push runs [`.github/workflows/build.yml`](.github/workflows/build.yml) on Windows:
1. builds the Release version (any compiler warning fails the build),
2. runs the 72 tests,
3. plays a full scripted session from [`tests/demo/`](tests/demo): a log-in attempt with no account that leads to opening one, a first deposit, a withdrawal over the limit and then a correct one, a transfer to a missing account, a second customer with Rs 0.00 trying to withdraw, a transfer to yourself, a transfer larger than the balance and then a correct one, 3 wrong passwords that lock an account, a receipt check, and the admin unlocking the account,
4. edits the amount on a receipt and checks that SecureBank catches it.

The demo output and receipts are kept as a download on each run.

## Project structure

The rule: **screens only talk to the user; the rules live in the logic files.**

```
SecureBank.sln            Visual Studio solution (app + tests)
src/
  main.cpp                starts the program: load data, first-run setup, main menu
  config.h                the bank's name and the demo notices, in one place
  types.h                 Account, Transaction and BankData structs
  screens.cpp / .h        every screen: opening an account, log in, customer and admin menus
  ui.cpp / .h             reusable keyboard and screen helpers: showMenu, askYesNo, askAmount, askNumber
  auth.cpp / .h           create account, log in, lockout, change password, unlock
  bank.cpp / .h           check functions and money actions: deposit, withdraw, transfer, limits
  receipt.cpp / .h        build, save and verify receipts
  security.cpp / .h       salt, password hashing, username and password rules
  storage.cpp / .h        read and write the data files, activity log
  utils.cpp / .h          text and number helpers: money format, masking, dates
tests/tests.cpp           72 checks for the logic files
tests/demo/               keyboard input for the scripted demo
docs/                     PLAN.md, SAFETY.md, sample-session.txt
.github/workflows/        the automatic build, tests and demo
data/                     accounts.txt, transactions.txt, activity_log.txt (created on first run)
receipts/                 receipt_000001.txt, receipt_000002.txt, ...
```

The data files are plain text, one record per line, with fields split by `|`. They are ignored by git, so no test data ends up in the repository.

To rename the bank, change `BANK_NAME` in `src/config.h`.

## Honest limits

- **The password hash is a learning version.** It uses FNV-1a, a simple hash, so the code stays readable. Real systems use Argon2id or bcrypt from a tested library.
- **The salt comes from `rand()`**, which is predictable. Real systems use a cryptographic random source.
- **The data files are not encrypted.** Anyone with access to the computer can read balances and names (not passwords).
- **One user at a time.** Two copies of the program running together could overwrite each other's changes.
- **The admin account does not lock**, so it can never be locked out. A real bank would protect admins with a second factor (OTP) instead.

## Next steps

See [docs/PLAN.md](docs/PLAN.md). Next is phase 2: opening an account the way a Pakistani bank does (CNIC format, age 18+, mobile number, account type, transaction PIN, IBAN, and money out blocked until a bank officer verifies the customer).

## License

MIT. See [LICENSE](LICENSE).
