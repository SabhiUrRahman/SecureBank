#include "complaints.h"
#include "utils.h"

using namespace std;

string complaintCategory(int choice) {
    if (choice == 1) return "Wrong or failed transaction";
    if (choice == 2) return "Money taken without my permission";
    if (choice == 3) return "Account or login problem";
    if (choice == 4) return "Something else";
    return "";
}

string fileComplaint(vector<Complaint>& complaints, int accountNumber,
                     const string& category, const string& text, int& ticket) {
    if (category == "") return "Please choose what the problem is about.";
    if (text.size() < 10 || !isSafeText(text, 200)) {
        return "Please describe the problem in 10 to 200 normal characters (no | sign).";
    }
    Complaint c;
    c.id = 1;
    for (size_t i = 0; i < complaints.size(); i++) {
        if (complaints[i].id >= c.id) {
            c.id = complaints[i].id + 1;
        }
    }
    c.accountNumber = accountNumber;
    c.category = category;
    c.text = text;
    c.status = "OPEN";
    c.reply = "";
    c.createdAt = currentDateTime();
    c.closedBy = "";
    complaints.push_back(c);
    ticket = c.id;
    return "";
}

int findComplaint(const vector<Complaint>& complaints, int ticket) {
    for (size_t i = 0; i < complaints.size(); i++) {
        if (complaints[i].id == ticket) {
            return (int)i;
        }
    }
    return -1;
}

vector<int> complaintsOf(const vector<Complaint>& complaints, int accountNumber) {
    vector<int> found;
    for (size_t i = 0; i < complaints.size(); i++) {
        if (complaints[i].accountNumber == accountNumber) {
            found.push_back((int)i);
        }
    }
    return found;
}

vector<int> openComplaints(const vector<Complaint>& complaints) {
    vector<int> found;
    for (size_t i = 0; i < complaints.size(); i++) {
        if (complaints[i].status == "OPEN") {
            found.push_back((int)i);
        }
    }
    return found;
}

string closeComplaint(vector<Complaint>& complaints, int ticket, const string& reply, const string& staff) {
    int index = findComplaint(complaints, ticket);
    if (index == -1) return "Complaint not found.";
    if (complaints[index].status != "OPEN") return "This complaint is already closed.";
    if (reply.size() < 5 || !isSafeText(reply, 200)) {
        return "The reply must be 5 to 200 normal characters (no | sign).";
    }
    complaints[index].status = "CLOSED";
    complaints[index].reply = reply;
    complaints[index].closedBy = staff;
    return "";
}
