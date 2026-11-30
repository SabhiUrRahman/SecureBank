#include "alerts.h"
#include "utils.h"

using namespace std;

void addAlert(vector<Alert>& alerts, int accountNumber, const string& message) {
    Alert a;
    a.accountNumber = accountNumber;
    a.dateTime = currentDateTime();
    a.message = message;
    // The '|' sign separates fields in the data file, so it must never appear in a message.
    for (size_t i = 0; i < a.message.size(); i++) {
        if (a.message[i] == '|' || a.message[i] == '\n') {
            a.message[i] = ' ';
        }
    }
    a.read = false;
    alerts.push_back(a);
}

int unreadAlerts(const vector<Alert>& alerts, int accountNumber) {
    int count = 0;
    for (size_t i = 0; i < alerts.size(); i++) {
        if (alerts[i].accountNumber == accountNumber && !alerts[i].read) {
            count++;
        }
    }
    return count;
}

vector<Alert> latestAlerts(const vector<Alert>& alerts, int accountNumber, int count) {
    vector<Alert> mine;
    for (size_t i = 0; i < alerts.size(); i++) {
        if (alerts[i].accountNumber == accountNumber) {
            mine.push_back(alerts[i]);
        }
    }
    vector<Alert> last;
    int start = (int)mine.size() - count;
    if (start < 0) {
        start = 0;
    }
    for (int i = start; i < (int)mine.size(); i++) {
        last.push_back(mine[i]);
    }
    return last;
}

void markAlertsRead(vector<Alert>& alerts, int accountNumber) {
    for (size_t i = 0; i < alerts.size(); i++) {
        if (alerts[i].accountNumber == accountNumber) {
            alerts[i].read = true;
        }
    }
}
