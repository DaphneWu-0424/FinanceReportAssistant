#pragma once

namespace ledger {

    struct Budget {
        int year{0};
        int month{0};
        double totalBudget{0.0}; // expense budget of the month
    };
}