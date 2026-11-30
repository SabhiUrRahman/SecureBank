#ifndef SCREENS_H
#define SCREENS_H

#include "types.h"

// The screens a person moves through. Each screen only talks to the user;
// the rules (limits, passwords, balances) live in bank.cpp and auth.cpp.

void firstRunSetup(BankData& bank);   // the bank needs an admin before it opens
void mainMenu(BankData& bank);        // runs until the user chooses Exit

#endif
