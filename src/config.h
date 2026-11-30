#ifndef CONFIG_H
#define CONFIG_H

#include <string>

// The bank's name lives here only, so renaming the bank is a one-line change.
const std::string BANK_NAME = "SecureBank";

// Shown on the start screen. See docs/SAFETY.md for why this matters.
const std::string DEMO_NOTICE = "Simulation for learning. Not a real bank. No real money.";

// Printed at the top and bottom of every receipt.
const std::string RECEIPT_NOTICE = "DEMO ONLY - NOT A REAL PAYMENT";

// Real CNIC numbers never start with 0, so accepting only practice numbers that
// start with 00000 means nobody's real CNIC can ever be stored (see docs/SAFETY.md).
const std::string DEMO_CNIC_PREFIX = "00000";

// The 4-letter bank code inside our IBANs. No real bank uses it.
const std::string IBAN_BANK_CODE = "DEMO";

#endif
