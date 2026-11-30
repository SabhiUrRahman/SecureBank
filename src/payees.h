#ifndef PAYEES_H
#define PAYEES_H

#include <string>
#include <vector>
#include "types.h"

// Saved receivers ("payees" or "beneficiaries"). Like a real bank app, money can
// only be sent to a saved payee, and saving one needs a one-time code.

const int MAX_PAYEES = 20;

// Indexes (in 'payees') of everyone this account has saved, oldest first.
std::vector<int> payeesOf(const std::vector<Beneficiary>& payees, int ownerAccount);
int findPayee(const std::vector<Beneficiary>& payees, int ownerAccount, int payeeAccount);

// Each returns "" when fine, or the reason it is not.
std::string checkNickname(const std::string& nickname);
std::string checkNewPayee(const std::vector<Account>& accounts, const std::vector<Beneficiary>& payees,
                          int ownerIndex, int payeeAccount);
std::string addPayee(const std::vector<Account>& accounts, std::vector<Beneficiary>& payees,
                     int ownerIndex, int payeeAccount, const std::string& nickname);
std::string removePayee(std::vector<Beneficiary>& payees, int ownerAccount, int payeeAccount);

#endif
