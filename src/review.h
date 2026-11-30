#ifndef REVIEW_H
#define REVIEW_H

#include <string>
#include <vector>
#include "types.h"

// Staff review of risky actions, with the maker-checker rule banks use:
// one staff member asks (the maker), a different one decides (the checker),
// so no single person can move money or open an account alone.

// ---------- held transfers ----------

// Stops a transfer for a staff check: nothing moves, the amount is set aside.
std::string holdTransfer(BankData& bank, int fromIndex, int toAccount, Paisa amount,
                         const std::string& reason, int& heldId);
int findHeld(const std::vector<HeldTransfer>& held, int id);

// Officer: the customer confirmed the transfer, so ask a manager to release it.
std::string recommendRelease(BankData& bank, int heldId, const std::string& officer, int& approvalId);
// Officer or manager: stop it for good. Safe, so one person may do it.
std::string rejectHeld(BankData& bank, int heldId, const std::string& staff);

// ---------- approvals (maker-checker) ----------

// kind is "RELEASE" (target = held transfer id) or "UNLOCK" (target = account number).
std::string requestApproval(BankData& bank, const std::string& kind, int target,
                            const std::string& note, const std::string& maker, int& approvalId);
int findApproval(const std::vector<Approval>& approvals, int id);
std::vector<int> waitingApprovals(const std::vector<Approval>& approvals);

// Checker: approves (and carries out) or rejects a request. The checker can never be
// the maker. On an approved RELEASE, 'made' is the transfer, for the receipt.
std::string decideApproval(BankData& bank, int approvalId, const std::string& checker,
                           bool approve, Transaction& made);

#endif
