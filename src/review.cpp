#include "review.h"
#include "auth.h"
#include "bank.h"
#include "utils.h"

using namespace std;

// ---------- held transfers ----------

int findHeld(const vector<HeldTransfer>& held, int id) {
    for (size_t i = 0; i < held.size(); i++) {
        if (held[i].id == id) {
            return (int)i;
        }
    }
    return -1;
}

string holdTransfer(BankData& bank, int fromIndex, int toAccount, Paisa amount,
                    const string& reason, int& heldId) {
    if (amount <= 0 || amount > availableBalance(bank.accounts[fromIndex])) {
        return "Not enough balance to set this amount aside.";
    }
    HeldTransfer h;
    h.id = 1;
    for (size_t i = 0; i < bank.held.size(); i++) {
        if (bank.held[i].id >= h.id) {
            h.id = bank.held[i].id + 1;
        }
    }
    h.fromAccount = bank.accounts[fromIndex].accountNumber;
    h.toAccount = toAccount;
    h.amount = amount;
    h.reason = reason;
    h.requestedAt = currentDateTime();
    h.status = "WAITING";
    h.officer = "";
    h.manager = "";
    bank.held.push_back(h);
    bank.accounts[fromIndex].heldAmount += amount;     // set aside, so it cannot be spent twice
    heldId = h.id;
    return "";
}

// Gives the set-aside money back to the sender's available balance.
static void releaseHold(BankData& bank, const HeldTransfer& h) {
    int from = findAccountByNumber(bank.accounts, h.fromAccount);
    if (from != -1) {
        bank.accounts[from].heldAmount -= h.amount;
        if (bank.accounts[from].heldAmount < 0) {
            bank.accounts[from].heldAmount = 0;
        }
    }
}

string recommendRelease(BankData& bank, int heldId, const string& officer, int& approvalId) {
    int index = findHeld(bank.held, heldId);
    if (index == -1) return "Held transfer not found.";
    if (bank.held[index].status != "WAITING") return "This transfer is not waiting for a check.";
    string problem = requestApproval(bank, "RELEASE", heldId,
                                     "Customer confirmed the transfer", officer, approvalId);
    if (problem != "") return problem;
    bank.held[index].status = "RECOMMENDED";
    bank.held[index].officer = officer;
    return "";
}

string rejectHeld(BankData& bank, int heldId, const string& staff) {
    int index = findHeld(bank.held, heldId);
    if (index == -1) return "Held transfer not found.";
    HeldTransfer& h = bank.held[index];
    if (h.status != "WAITING" && h.status != "RECOMMENDED") return "This transfer was already decided.";
    releaseHold(bank, h);
    h.status = "REJECTED";
    h.manager = staff;
    return "";
}

// ---------- approvals ----------

int findApproval(const vector<Approval>& approvals, int id) {
    for (size_t i = 0; i < approvals.size(); i++) {
        if (approvals[i].id == id) {
            return (int)i;
        }
    }
    return -1;
}

vector<int> waitingApprovals(const vector<Approval>& approvals) {
    vector<int> found;
    for (size_t i = 0; i < approvals.size(); i++) {
        if (approvals[i].status == "WAITING") {
            found.push_back((int)i);
        }
    }
    return found;
}

string requestApproval(BankData& bank, const string& kind, int target,
                       const string& note, const string& maker, int& approvalId) {
    if (kind != "RELEASE" && kind != "UNLOCK") return "Unknown kind of request.";
    if (!isSafeText(note, 120)) return "The note must be 1 to 120 normal characters (no | sign).";
    for (size_t i = 0; i < bank.approvals.size(); i++) {
        const Approval& a = bank.approvals[i];
        if (a.status == "WAITING" && a.kind == kind && a.target == target) {
            return "The same request is already waiting for a manager.";
        }
    }
    Approval a;
    a.id = 1;
    for (size_t i = 0; i < bank.approvals.size(); i++) {
        if (bank.approvals[i].id >= a.id) {
            a.id = bank.approvals[i].id + 1;
        }
    }
    a.kind = kind;
    a.target = target;
    a.note = note;
    a.maker = maker;
    a.checker = "";
    a.status = "WAITING";
    a.createdAt = currentDateTime();
    bank.approvals.push_back(a);
    approvalId = a.id;
    return "";
}

string decideApproval(BankData& bank, int approvalId, const string& checker, bool approve, Transaction& made) {
    int index = findApproval(bank.approvals, approvalId);
    if (index == -1) return "Request not found.";
    Approval& a = bank.approvals[index];
    if (a.status != "WAITING") return "This request was already decided.";
    if (a.maker == checker) {
        return "You made this request, so a different staff member must decide it (maker-checker rule).";
    }

    if (a.kind == "RELEASE") {
        int heldIndex = findHeld(bank.held, a.target);
        if (heldIndex == -1) return "Held transfer not found.";
        HeldTransfer& h = bank.held[heldIndex];
        if (!approve) {
            string problem = rejectHeld(bank, h.id, checker);
            if (problem != "") return problem;
        } else {
            int from = findAccountByNumber(bank.accounts, h.fromAccount);
            if (from == -1) return "The sender's account no longer exists.";
            releaseHold(bank, h);
            string problem = transferApproved(bank.accounts, bank.transactions, from, h.toAccount, h.amount, made);
            if (problem != "") {
                h.status = "REJECTED";               // the money stays with the sender
                h.manager = checker;
                a.status = "REJECTED";
                a.checker = checker;
                return problem + " The transfer was stopped and the money stays with the sender.";
            }
            h.status = "RELEASED";
            h.manager = checker;
        }
    } else {
        if (approve) {
            string problem = unlockAccount(bank.accounts, a.target);
            if (problem != "") return problem;
        }
    }
    a.status = approve ? "APPROVED" : "REJECTED";
    a.checker = checker;
    return "";
}
