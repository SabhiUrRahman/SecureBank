# SecureBank plan

**Goal:** a console bank that works the way a Pakistani bank's branch and mobile app work, is easy for a customer to follow, and shows the security controls real banks use. It is written with first-semester C++ only (`struct`, functions, loops, `string`, `vector`, files, `ctime`).

**Ground rule:** it is a simulation. No real money, no real CNIC numbers, no real SMS, and no real bank's name or codes. Demo data is made up.

---

## 1. How real banks in Pakistan work (research summary)

### Opening an account
- A valid **CNIC** is the base requirement. Identity is checked with **NADRA biometric verification** (fingerprint or face) or a **NADRA Verisys** check. [SBP onboarding framework]
- With biometric verification the account can open **instantly**. When Verisys is used instead, the account opens, but **debit transactions stay blocked until verification is done** (Asaan account rules). [SBP Asaan guidelines, NBP FAQ]
- Opening deposit is small: under the Asaan guidelines a bank may not ask for more than **Rs 100**. [SBP FAQ]
- A registered **mobile number** is part of opening, especially for digital accounts. [SBP Asaan Mobile Account]

### Logging in and devices (mobile app security)
- **Device binding:** the app is tied to the customer's device. There is a cap on how many devices can be registered, the customer can see and remove devices, and **every new device triggers an alert**. [SBP mobile app security framework 2023, as reported]
- **Cooling-off:** after a device change, no transactions for **2 hours** (one bank FAQ: OTP, then biometrics, then a 2-hour wait). Some reports say the same 2 hours applies before other key changes (new mobile number, email, higher limits). [Al Baraka FAQ, Pakera]
- Passwords can be reset only from a registered device. [Pakera]
- **OTPs** are still allowed by SBP, including time-based OTPs. [FortaNix summary]

### Sending money
- Transfers go to other accounts through **IBFT** or **Raast**. Each bank sets **daily limits** within SBP rules (Raast: a bank's upper limit may not be below **Rs 200,000 per transaction**), and the app must show the limit and how much is left. [SBP DISD circular letter 02 of 2022]
- Banks set **reasonable default limits**. Customers can raise or lower them after checks, and raising a limit falls under the cooling-off rule. [Pakera]

### Alerts
- Since 2019 banks must send a **free SMS (and email) alert for every digital transaction**, right after it happens. App transactions may use push or in-app alerts instead (2024). [SBP PSD circular 09 of 2018, PSPOD CL 01 of 2022]

### Fraud monitoring
- Banks must watch for patterns such as **a new device followed by a password reset**, or **a new device followed by several new beneficiaries and transfers**. [Pakera]
- For branchless banking wallets, money received cannot be cashed out for **2 hours**, so the customer has time to report fraud. [SBP clarification, Express Tribune]

> Some device and cooling-off details come from bank FAQs and news reports, not from the SBP circular text itself. Where our version uses a number, it is written as **our choice**.

---

## 2. The customer journey (how SecureBank will feel)

```
New customer                          Existing customer
     |                                       |
Open account (6 short steps)          Log in: username + password
     |                                       |
Identity check: "pending"             OTP from the in-app SMS inbox
(money in allowed, money out           |
 blocked until a bank officer          Home screen: balance, account no./IBAN,
 verifies it)                          last login time, new alerts
     |                                       |
First deposit                          Send money, statements, receipts,
     |                                 alerts, beneficiaries, limits, help
Home screen  <---------------------------+
```

### Opening an account (customer)
1. Full name
2. CNIC number in the format `00000-1234567-1` (format check only; the simulation accepts only practice numbers starting with `00000`, so no real CNIC is ever stored)
3. Date of birth (must be 18 or older)
4. Mobile number in the format `03xx-xxxxxxx`
5. Account type: **Asaan account** (lower limits) or **Current account**
6. Username, password and a 4-digit **transaction PIN (MPIN)**
7. Review screen, accept the terms, confirm
8. Account number and **IBAN** are shown. Status: **identity check pending**.

### Using the account (customer)
- **Home screen:** name, masked account number, balance, daily limit left, last login time ("Not you? Block your account"), unread alerts.
- **Deposit** (cash at branch or ATM, simulated). Allowed even while identity is pending.
- **Withdraw / send money:** blocked until identity is verified, with a clear message saying why.
- **Send money:** pick a saved beneficiary or add one (account number, then masked name check, then OTP). Then amount, review screen, MPIN, receipt and alert.
- **Statements:** mini statement, and full statement for a date range saved as a file.
- **Receipts:** every transaction gets one, and anyone can verify a receipt.
- **Alerts inbox:** the "SMS" for logins, new devices, transactions and setting changes.
- **Settings:** change password, change MPIN, lower or raise the daily limit (raising waits 2 hours).
- **Help:** "Block my account now" (lost phone or suspicious activity), report a problem (complaint with a ticket number), and FAQs.

### Bank staff
- **Bank officer:** verify new customers (removes the debit block), unblock or unlock accounts after checks, answer complaints.
- **Branch manager:** approve what an officer started for sensitive actions (for example unblocking a blocked account, or releasing a held transfer). This is the **maker-checker** rule banks use, so one person alone cannot move money or open access.
- **Reports:** all accounts, total deposits, held transfers, open complaints, activity log.

---

## 3. Security features

| # | Security feature | What real banks do | Our version (first-semester C++) |
|---|---|---|---|
| 1 | Password storage | Strong one-way hashes | Salted SHA-256 written from scratch and checked against the official test vectors, 5,000 rounds; old hashes upgraded at login (done) |
| 2 | Wrong-password lockout | Lock after a few tries | 3 tries, then locked; only staff can unlock (done) |
| 3 | No username guessing | Same message for every login failure | Same message and same work for both (done) |
| 4 | Two-step login (OTP) | SMS or app OTP | 6-digit OTP shown in a simulated phone, valid 2 minutes, 3 tries; also confirms the mobile number at opening (done) |
| 5 | Transaction PIN | MPIN/TPIN before money leaves | 4-digit PIN, stored hashed, asked before every transfer or withdrawal; 3 wrong PINs lock the account (done) |
| 6 | Session timeout | App logs out when idle | Log out after 5 minutes without input (our choice), checked with `time()` (done) |
| 7 | Last login shown | "Last login: ..." | Shown on every login with the failed attempts since then, and a "Block my account" option (done) |
| 8 | Device binding | Registered devices, cap, alert, 2-hour cooling-off | This computer gets a device ID; logging in on a new device (after the OTP) sends an alert and blocks money out for 2 hours (done) |
| 9 | Beneficiaries | Add payee with OTP | Payees saved per customer; adding one needs OTP and sends an alert; transfers go only to saved payees (done) |
| 10 | Limits | Default daily limits, customer can change | Daily limit per account type; lowering is instant, raising needs a code and waits 2 hours (done) |
| 11 | Alerts | Free alert for every transaction | Alert in the inbox for every login, transaction and setting change, also for the receiver of a transfer (done) |
| 12 | Identity check (KYC) | NADRA check; debit blocked until verified | "Pending" status; money out blocked until an officer verifies (done) |
| 13 | Customer self-block | Helpline or app block | "Block my account" in the menu, and from the main menu before logging in with username, CNIC and date of birth (done) |
| 14 | Fraud rules | Monitor risky patterns | Hold a transfer for staff review when: Rs 10,000 or more to a payee added in the last 24 hours, Rs 50,000 or more, or password changed in the last 2 hours (our rules; a new device is blocked by the cooling-off instead) (done) |
| 15 | Maker-checker | Two people for sensitive staff actions | Officer starts, manager approves; the maker can never be the checker (done) |
| 16 | Receipts | Transaction reference you can check | Receipts checked against bank records (done) |
| 17 | Masking | Partial account numbers and names | Done; CNIC and mobile masked the same way |
| 18 | Audit log | Records every action | Sealed activity log: each line carries a SHA-256 of the previous line, the last seal is kept in a separate file, and the staff log screen checks it (done) |
| 19 | Input checks | Strict validation | Every input checked before use (done); CNIC, mobile, date and IBAN checks added |
| 20 | Money accuracy | Exact amounts | Whole paisa, never `double` (done) |

---

## 4. Client-friendly rules (for every screen)

1. Plain words. No codes or error numbers on screen.
2. Long tasks are split into numbered steps ("Step 2 of 6").
3. A typo never throws the user back to the menu: the question is asked again.
4. Typing `0` cancels, and the screen says so.
5. Money never moves without a **review screen** and a final yes.
6. After every action the screen says what happened and what happens next ("Receipt saved", "Your identity check is pending: a bank officer will verify it").
7. When something is not allowed, the message says **why** and **what to do** ("Money out is blocked until your identity is verified. Visit a branch officer.").
8. The home screen always shows balance, limit left and unread alerts.

---

## 5. What stays simulated (and why)

| Real bank | SecureBank |
|---|---|
| NADRA biometric / Verisys | CNIC format check and a bank officer's "verify" step |
| SMS to the mobile number | In-app "SMS inbox" |
| Phone or device ID | A random device ID saved on this computer |
| IBFT / Raast to other banks | Transfers inside SecureBank only |
| Real IBAN | IBAN format with correct check digits and a made-up bank code that no real bank uses |
| Cash at a counter or ATM | "Cash deposit" menu option |
| Random numbers from a secure source | `rand()`, with a note that real systems use a cryptographic source |

---

## 6. Code structure (reusable)

The rule: **screens only talk to the user; the rules live in logic files.** Every check is one function that both the screen (to warn early) and the logic (before changing anything) use.

| File | Job | Example functions |
|---|---|---|
| `types.h` | All structs | `Account`, `Transaction`, `Beneficiary`, `Alert`, `Complaint`, `BankData` |
| `utils.cpp` | Text and number helpers | `formatMoney`, `parseMoney`, `maskAccount`, `isValidCnic`, `isValidMobile`, `ageFromDate`, `makeIban` |
| `security.cpp` | Hashes and rules | `hashPassword`, `makeOtp`, `checkPasswordRules`, `checkPinRules` |
| `auth.cpp` | Accounts and logins | `createAccount`, `login`, `verifyOtp`, `changePassword`, `blockAccount` |
| `bank.cpp` | Money rules | `checkWithdraw`, `checkTransfer`, `withdraw`, `transfer`, `dailyLimitLeft` |
| `beneficiary.cpp` | Saved payees | `addBeneficiary`, `findBeneficiary` |
| `alerts.cpp` | SMS inbox | `sendAlert`, `unreadAlerts` |
| `fraud.cpp` | Fraud rules | `shouldHoldTransfer` |
| `receipt.cpp` | Receipts | `buildReceipt`, `verifyReceipt` |
| `storage.cpp` | Files | `loadBank`, `saveBank`, `logActivity` |
| `ui.cpp` | Keyboard and screen helpers | `showMenu`, `askYesNo`, `askAmount`, `askNumber`, `showError` |
| `screens.cpp` | Customer and staff screens | `openAccountFlow`, `loginFlow`, `sendMoneyFlow`, `officerMenu` |
| `main.cpp` | Start the program | load, first-run setup, main menu |

---

## 7. Order of work

Each phase ends with a build, the tests, the scripted demo on GitHub Actions, and a short note in the README.

| Phase | What gets built | New tests / demo |
|---|---|---|
| **1. Human flow** (done) | No account? Open one first; auto-login after opening; ask again on typos; reusable `ui.cpp` and `screens.cpp`; check functions | Login fails, user opens an account, deposits, sends money |
| **2. Account opening like a bank** (done) | CNIC, date of birth (18+), mobile, account type, MPIN, terms, IBAN with check digits, identity pending + officer verify | Invalid CNIC/age/mobile rejected; money out blocked until verified |
| **3. Login security** (done) | OTP inbox, session timeout, last login (the PIN arrived in phase 2) | Wrong OTP 3 times; expired OTP; idle logout |
| **4. Payees, limits, alerts** (done) | Beneficiaries with OTP, daily limits (lower now, raise after 2 hours), alert for everything | Daily limit reached; new payee alert |
| **5. Fraud and staff** (done) | Device ID + 2-hour cooling-off, fraud hold, officer and manager roles (maker-checker), self-block, complaints | Transfer held, then approved by two staff |
| **6. Stronger proof** (done) | SHA-256 from scratch, hash-chained activity log, statement by date range | Official SHA-256 test vectors; edited log line detected |

---

## Sources

- SBP, Consolidated Customer Onboarding Framework (2025): https://www.sbp.org.pk/bprd/2025/C1-Consolidated-Customer-Onboarding-Framework.pdf
- SBP, Asaan account guidelines (2015): https://www.sbp.org.pk/bprd/2015/C11-Guidelines.pdf
- SBP FAQs: https://www.sbp.org.pk/Finc/FAQs.html
- NBP, Asaan account FAQs: https://nbp.com.pk/asaan/NBP-Asaan-FAQs.aspx
- SBP, DISD circular letter 02 of 2022 (Raast limits): https://www.sbp.org.pk/disd/2022/CL2.htm
- SBP, PSD circular 09 of 2018 (free transaction alerts): https://www.sbp.org.pk/psd/2018/C9.htm
- SBP, PSPOD circular letter 01 of 2022 (alerts not sent on time): https://www.sbp.org.pk/psd/2022/CL1.htm
- Al Baraka digital banking FAQs (device change, 2-hour cooling-off): https://www.albaraka.com.pk/uploads/Updated-FAQs-AlBaraka.pdf
- Express Tribune, SBP clarifies two-hour cooling period: https://tribune.com.pk/story/2569464/sbp-clarifies-two-hour-cooling-period-applies-only-to-branchless-banking-transactions
- Pakera, bank app security check (devices, limits, fraud patterns): https://pakera.pk/bank-app-security-check-registered-devices-transfer-limit-sbp-pakistan/
- FortaNix, SBP authentication and MFA summary: https://fortanixor.com/compliance/pakistan
- SBP, Enterprise Technology Governance & Risk Management Framework (2017): https://www.sbp.org.pk/bprd/2017/C5.htm
