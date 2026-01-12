#pragma once

#include "ledger/finance_app.h"

namespace ledger::cli {

    int runInteractive(ledger::FinanceApp& app);
    int runRpc(ledger::FinanceApp& app);

}