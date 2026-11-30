#ifndef FRAUD_H
#define FRAUD_H

#include <string>
#include "types.h"

// Simple fraud rules (our own, in the spirit of what banks watch for). A transfer
// that matches one is not sent at once: it waits until two staff members check it.

const Paisa FRAUD_LARGE_AMOUNT = 5000000LL;            // Rs 50,000 or more
const Paisa FRAUD_NEW_PAYEE_AMOUNT = 1000000LL;        // Rs 10,000 or more ...
const long long FRAUD_NEW_PAYEE_SECONDS = 24 * 60 * 60;    // ... to a payee added in the last 24 hours
const long long FRAUD_NEW_PASSWORD_SECONDS = 2 * 60 * 60;  // password changed in the last 2 hours

// Returns why this transfer should wait for a staff check, or "" if it can go at once.
std::string fraudReason(const Account& sender, const Beneficiary& payee, Paisa amount, long long now);

#endif
