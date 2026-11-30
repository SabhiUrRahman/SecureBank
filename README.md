# SecureBank

A console bank system in C++, written with first-semester tools only: `struct`, functions, loops, `string`, `vector` and file handling. No outside libraries.

It works like a small bank: open an account, log in, deposit, withdraw, transfer, get a receipt for every transaction, and check later that a receipt has not been changed. On top of that, it shows the basic security ideas every real banking app needs.

> **Learning project.** It is a simulation. It never uses real money, cards or bank data. The password hashing is a learning version, not something to use in a real product (see [Honest limits](#honest-limits)).

## Features

**Customers**
- Open an account with a username, full name and password (password typed twice, shown as `*`)
- Log in and log out
- Check balance, deposit, withdraw
- Transfer to another account: shows the receiver's masked name, asks for confirmation and the password again
- Mini statement of the last 10 transactions
- Change password
- A receipt for every deposit, withdrawal and transfer, printed and saved in `receipts/`

**Bank admin** (created on the first run)
- See all accounts and their status
- Unlock accounts that were locked after wrong passwords
- Total money in the bank
- Recent activity log

**Anyone**
- Verify a receipt: SecureBank compares the receipt file with its own records and reports what was changed

## Security ideas in the code

| Idea | Where | Why it matters |
|---|---|---|
| Passwords are never stored, only a salted hash | `security.cpp` | If the data file leaks, the passwords do not |
| Random salt per user, new salt on every password change | `security.cpp`, `auth.cpp` | Same password, different hash: one cracked hash does not reveal others |
| 100,000 hash rounds | `security.cpp` | Every password guess costs more time |
| Password rules (length, letter + digit, not the username) | `security.cpp` | Blocks the easiest guesses |
| Same message for "no such user" and "wrong password", and the same work for both | `auth.cpp` | An attacker cannot find out which usernames exist |
| Account locks after 3 wrong passwords | `auth.cpp` | Stops password guessing; only the admin can unlock |
| Password asked again before a transfer | `main.cpp` | Someone at an unlocked screen cannot send money |
| Money stored as whole paisa (`long long`), never `double` | `types.h`, `utils.cpp` | No rounding errors |
| Strict input checks (amounts, menu choices, names without `\|`) | `utils.cpp` | Bad input cannot break or fake a record in the data files |
| Limits per deposit, withdrawal and transfer | `bank.h` | Limits the damage of a stolen session |
| Account numbers and names are masked on screens and receipts | `utils.cpp`, `receipt.cpp` | Shows only what the user needs |
| Activity log without passwords | `storage.cpp` | The admin can see what happened, and the log is safe to read |
| Receipts are checked against the bank's records | `receipt.cpp` | An edited receipt is caught, with the exact field that changed |

## Run it in Visual Studio

1. Install Visual Studio 2026 (Community is free) with the **Desktop development with C++** workload.
2. Open `SecureBank.sln`.
3. Press **F5** (or **Ctrl+F5** to run without the debugger).
4. On the first run, create the admin account. Then open a customer account from the main menu.

Using Visual Studio 2022? Right-click the solution, choose **Retarget solution**, then build.

**Windows blocked `SecureBank.exe`?** On PCs with Smart App Control turned on, Windows can block new programs that are not signed, including ones you build yourself. The code is fine; the GitHub Actions run below builds and runs it on a clean Windows machine. Turning Smart App Control off fixes it locally, but it cannot be turned back on without resetting Windows, so decide that for yourself.

### Run the tests

In Solution Explorer, right-click **SecureBank.Tests** > **Set as Startup Project**, then press **Ctrl+F5**. Every check prints `PASS` or `FAIL`, with a total at the end.

### Automatic checks on GitHub

Every push runs [`.github/workflows/build.yml`](.github/workflows/build.yml) on Windows:
1. builds the Release version (any compiler warning fails the build),
2. runs the 58 tests,
3. plays a full scripted session from [`tests/demo/`](tests/demo): admin setup, two customers, deposit, withdrawal, a blocked withdrawal over the limit, a transfer, 3 wrong passwords that lock an account, a receipt check and the admin unlocking the account,
4. edits the amount on a receipt and checks that SecureBank catches it.

The demo output and receipts are kept as a download on each run.

## Project structure

```
SecureBank.sln            Visual Studio solution (app + tests)
src/
  main.cpp                menus and screens
  types.h                 Account and Transaction structs
  auth.cpp / .h           sign up, log in, lockout, change password, unlock
  bank.cpp / .h           deposit, withdraw, transfer, statements, limits
  receipt.cpp / .h        build, save and verify receipts
  security.cpp / .h       salt, password hashing, username and password rules
  storage.cpp / .h        read and write the data files, activity log
  utils.cpp / .h          input, money format, masking, dates
tests/tests.cpp           58 checks for the logic above
tests/demo/               keyboard input for the scripted demo
.github/workflows/        the automatic build, tests and demo
data/                     accounts.txt, transactions.txt, activity_log.txt (created on first run)
receipts/                 receipt_000001.txt, receipt_000002.txt, ...
```

The data files are plain text, one record per line, with fields split by `|`. They are ignored by git, so no test data ends up in the repository.

## Honest limits

- **The password hash is a learning version.** It uses FNV-1a, a simple hash, so the code stays readable. Real systems use Argon2id or bcrypt from a tested library.
- **The salt comes from `rand()`**, which is predictable. Real systems use a cryptographic random source.
- **The data files are not encrypted.** Anyone with access to the computer can read balances and names (not passwords).
- **One user at a time.** Two copies of the program running together could overwrite each other's changes.
- **The admin account does not lock**, so it can never be locked out. A real bank would protect admins with a second factor (OTP) instead.

## Next steps

- Replace the learning hash with SHA-256 written from scratch and checked against official test vectors
- Signed receipts that anyone can verify without access to the bank's files
- A daily transfer limit
- A version with deliberate bugs, plus write-ups of each attack and fix

## License

MIT. See [LICENSE](LICENSE).
