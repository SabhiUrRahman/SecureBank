#include "fraud.h"
#include "utils.h"

using namespace std;

string fraudReason(const Account& sender, const Beneficiary& payee, Paisa amount, long long now) {
    // A thief who changed the password usually moves money quickly afterwards.
    if (sender.passwordChangedAt > 0 && now - sender.passwordChangedAt < FRAUD_NEW_PASSWORD_SECONDS) {
        return "The password was changed less than 2 hours ago.";
    }
    // A new payee plus a big amount is the usual pattern after an account is taken over.
    if (payee.addedAtSeconds > 0 && now - payee.addedAtSeconds < FRAUD_NEW_PAYEE_SECONDS &&
        amount >= FRAUD_NEW_PAYEE_AMOUNT) {
        return "New payee (added in the last 24 hours) and " + formatMoney(FRAUD_NEW_PAYEE_AMOUNT) + " or more.";
    }
    if (amount >= FRAUD_LARGE_AMOUNT) {
        return "Large transfer (" + formatMoney(FRAUD_LARGE_AMOUNT) + " or more).";
    }
    return "";
}
