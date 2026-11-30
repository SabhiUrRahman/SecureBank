#include "payees.h"
#include "bank.h"
#include "utils.h"

#include <ctime>

using namespace std;

vector<int> payeesOf(const vector<Beneficiary>& payees, int ownerAccount) {
    vector<int> found;
    for (size_t i = 0; i < payees.size(); i++) {
        if (payees[i].ownerAccount == ownerAccount) {
            found.push_back((int)i);
        }
    }
    return found;
}

int findPayee(const vector<Beneficiary>& payees, int ownerAccount, int payeeAccount) {
    for (size_t i = 0; i < payees.size(); i++) {
        if (payees[i].ownerAccount == ownerAccount && payees[i].payeeAccount == payeeAccount) {
            return (int)i;
        }
    }
    return -1;
}

string checkNickname(const string& nickname) {
    if (nickname.size() < 2 || !isSafeText(nickname, 20)) {
        return "A nickname is 2 to 20 normal characters (no | sign), like \"Sara\" or \"Landlord\".";
    }
    return "";
}

string checkNewPayee(const vector<Account>& accounts, const vector<Beneficiary>& payees,
                     int ownerIndex, int payeeAccount) {
    // The same rules as sending money: a real customer account that is not your own.
    string problem = checkReceiver(accounts, ownerIndex, payeeAccount);
    if (problem != "") {
        return problem;
    }
    int owner = accounts[ownerIndex].accountNumber;
    int existing = findPayee(payees, owner, payeeAccount);
    if (existing != -1) {
        return "This account is already in your payees as \"" + payees[existing].nickname + "\".";
    }
    if ((int)payeesOf(payees, owner).size() >= MAX_PAYEES) {
        return "You can save up to " + to_string(MAX_PAYEES) + " payees. Remove one first.";
    }
    return "";
}

string addPayee(const vector<Account>& accounts, vector<Beneficiary>& payees,
                int ownerIndex, int payeeAccount, const string& nickname) {
    string problem = checkNewPayee(accounts, payees, ownerIndex, payeeAccount);
    if (problem == "") problem = checkNickname(nickname);
    if (problem != "") {
        return problem;
    }
    Beneficiary b;
    b.ownerAccount = accounts[ownerIndex].accountNumber;
    b.payeeAccount = payeeAccount;
    b.nickname = nickname;
    b.addedAt = currentDateTime();
    b.addedAtSeconds = (long long)time(0);
    payees.push_back(b);
    return "";
}

string removePayee(vector<Beneficiary>& payees, int ownerAccount, int payeeAccount) {
    int index = findPayee(payees, ownerAccount, payeeAccount);
    if (index == -1) {
        return "That account is not in your payees.";
    }
    payees.erase(payees.begin() + index);
    return "";
}
