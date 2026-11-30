#ifndef COMPLAINTS_H
#define COMPLAINTS_H

#include <string>
#include <vector>
#include "types.h"

// Customer complaints with ticket numbers. A bank officer replies and closes them.

std::string complaintCategory(int choice);          // 1-4 -> category name, "" otherwise
std::string fileComplaint(std::vector<Complaint>& complaints, int accountNumber,
                          const std::string& category, const std::string& text, int& ticket);
int findComplaint(const std::vector<Complaint>& complaints, int ticket);
std::vector<int> complaintsOf(const std::vector<Complaint>& complaints, int accountNumber);
std::vector<int> openComplaints(const std::vector<Complaint>& complaints);
std::string closeComplaint(std::vector<Complaint>& complaints, int ticket,
                           const std::string& reply, const std::string& staff);

#endif
