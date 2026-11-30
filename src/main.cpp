// SecureBank: a learning project that simulates a small bank in the console.
// No real money, cards or bank data are ever used.

#include <iostream>
#include <cstdlib>
#include <ctime>

#include "types.h"
#include "config.h"
#include "storage.h"
#include "screens.h"
#include "utils.h"

using namespace std;

int main() {
    srand((unsigned int)time(0));

    if (!foldersAreWritable()) {
        cout << BANK_NAME << " cannot write to its data/ and receipts/ folders.\n";
        cout << "Run it from the project folder (Visual Studio does this for you).\n";
        return 1;
    }

    BankData bank;
    int damaged = loadBank(bank);
    if (damaged > 0) {
        cout << "Warning: " << damaged << " damaged line(s) in the data files were skipped.\n";
    }

    cout << "\n==================================================\n";
    cout << "  " << toUpperCase(BANK_NAME) << "\n";
    cout << "  " << DEMO_NOTICE << "\n";
#ifdef SECUREBANK_DEMO_BUILD
    cout << "  DEMO BUILD for automated tests: one-time codes are always 123456.\n";
#endif
    cout << "==================================================\n";

    firstRunSetup(bank);
    mainMenu(bank);
    return 0;
}
