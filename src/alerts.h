#ifndef ALERTS_H
#define ALERTS_H

#include <string>
#include <vector>
#include "types.h"

// Alerts work like the SMS a bank must send after every digital transaction
// (SBP rule since 2019), plus alerts for logins and setting changes.
// An alert never contains a password, a PIN or a one-time code.

void addAlert(std::vector<Alert>& alerts, int accountNumber, const std::string& message);
int unreadAlerts(const std::vector<Alert>& alerts, int accountNumber);
std::vector<Alert> latestAlerts(const std::vector<Alert>& alerts, int accountNumber, int count);  // oldest first
void markAlertsRead(std::vector<Alert>& alerts, int accountNumber);

#endif
