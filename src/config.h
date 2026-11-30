#ifndef CONFIG_H
#define CONFIG_H

#include <string>

// The bank's name lives here only, so renaming the bank is a one-line change.
const std::string BANK_NAME = "SecureBank";

// Shown on the start screen. See docs/SAFETY.md for why this matters.
const std::string DEMO_NOTICE = "Simulation for learning. Not a real bank. No real money.";

// Printed at the top and bottom of every receipt.
const std::string RECEIPT_NOTICE = "DEMO ONLY - NOT A REAL PAYMENT";

#endif
