#include <iostream>
#include <string>
#include "ledger/finance_app.h"
#include "ledger/cli.h"

int main(int argc, char* argv[]) {
    ledger::FinanceApp app("./data/records.csv", "./data/budgets.csv");

    if (!app.load()) {
        std::cerr << "[WARN] Failed to load history data. Starting with empty dataset.\n";
    }

    int code = 0;
    if (argc >= 2 && std::string(argv[1]) == "--rpc") {
        code = ledger::cli::runRpc(app);
    } else {
        code = ledger::cli::runInteractive(app);
    }

    if (!app.save()) {
        std::cerr << "[ERROR] Failed to save data. Please check ./data directory and permissions.\n";
        return 1;
    }
    return code;
}
