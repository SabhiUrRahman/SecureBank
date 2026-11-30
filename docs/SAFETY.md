# Safety and legal rules for this project

SecureBank is a **learning project**: a console program that simulates a bank on one computer. These rules keep it on the right side of Pakistani law and make sure nobody can mistake it for a real bank or misuse it.

> This is general information gathered for a student project, not legal advice. Before turning any part of this into a company, a public app or a service with real users, ask a lawyer and the State Bank of Pakistan (SBP).

## Laws that matter here

| Law | What it says (in short) | Why it matters to us |
|---|---|---|
| **Prevention of Electronic Crimes Act (PECA) 2016** | Electronic forgery (section 13), electronic fraud (section 14) and using someone's identity information without permission (section 16) are crimes. | A fake-looking receipt or a copy of a real bank's screens could be used to cheat people. Real CNIC numbers are identity information. |
| **National Cyber Crimes Investigation Agency (NCCIA)** | Set up in May 2024 under PECA; it took over the FIA's cybercrime wing and investigates PECA offences. | The agency that would deal with any misuse. |
| **Banking Companies Ordinance 1962, section 8** | Only a banking company may use the word "bank" (or words that suggest it) in its name, unless SBP allows it. The SECP list of restricted company-name words points to the same rule. | Fine as the name of a class project; never register a company, app-store listing or website with "bank" in its name without SBP permission. |
| **Payment Systems and Electronic Fund Transfers Act 2007** | Payment systems and electronic money services need SBP authorization. | The program must never move real money or connect to a real bank, Raast, IBFT or a wallet. |

## Rules we follow

1. **Simulation only.** No real money, no connection to any real bank or payment system, ever.
2. **Never pretend to be a real bank.** No real bank's name, logo, colours, screen design or IBAN bank code. The program says "Simulation for learning. Not a real bank." on the start screen.
3. **Receipts and statements say they are demos.** Every receipt carries `DEMO ONLY - NOT A REAL PAYMENT` and every statement `DEMO ONLY - NOT A REAL STATEMENT`. Never show either to anyone as proof of payment or income.
4. **Made-up data only.** Use invented names, CNIC numbers and mobile numbers in demos and tests. Do not type in your own or anyone else's real CNIC, card number or password from another account. The data files stay on the computer and are ignored by git, so they are never uploaded.
   - **The program enforces this for CNICs:** it accepts only practice numbers that start with `00000`. Real CNIC numbers never start with 0, so a real person's CNIC cannot be stored even by mistake (PECA section 16).
   - **IBANs use the bank code `DEMO`**, which no real bank uses, so a SecureBank IBAN can never be mistaken for a real account.
5. **Not online.** It stays a console program and source code. It is not hosted as a website or app that strangers could use or confuse with a real bank.
6. **Test only what you own.** Security tests run on this program and our own copies of it, never on a real bank, website or someone else's system.
7. **One-time codes stay secret.** Codes are never written to a file or the activity log. The fixed code `123456` exists only in the separate demo build used by the automated test on GitHub; that build says so on its start screen, and the normal build always makes random codes.
8. **Honest labels.** Anything simulated (NADRA check, SMS, OTP delivery, other banks) is labelled as simulated in the code, the screens and the README.

## Sources

- PECA 2016 text (Commonwealth policy repository): https://tradecca.thecommonwealth.org/policy-repository/prevention-of-electronic-crimes-act/
- Council of Europe, Pakistan cybercrime legal profile: https://rm.coe.int/octocom-legal-profile-pakistan/16809ebe79
- Dawn, government notifies NCCIA (May 2024): https://www.dawn.com/news/1831222/govt-notifies-new-cybercrime-investigation-agency-to-tackle-peca-offences
- Banking Companies Ordinance 1962: https://www.dpc.org.pk/laws/BankingCompaniesOrdinance-1962.pdf
- SECP, list of prohibited words in company names: https://www.secp.gov.pk/wp-content/uploads/2016/03/List-of-Prohibited-Words.pdf
- SBP notification under section 8 (use of the word "bank"): https://www.sbp.org.pk/notifications/bpd/2006/ntf1.htm
- Payment Systems and Electronic Fund Transfers Act 2007: https://www.sbp.org.pk/rtgs/EFT_Act_2007.pdf
