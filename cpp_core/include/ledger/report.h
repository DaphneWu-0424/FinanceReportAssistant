#pragma once

#include <string>
#include <vector>
#include "ledger/record.h"

namespace ledger {

    struct CategoryStat {
        std::string category;
        double totalAmount = 0.0;
    };

    struct MonthlySummary {
        int year = 0;
        int month = 0;
        double totalIncome = 0.0;
        double totalExpense = 0.0;
        double balance = 0.0;
        std::vector<CategoryStat> expenseByCategory;
    };

    MonthlySummary buildMonthlySummary (const std::vector<Record>& records, int year, int month);
    std::vector<CategoryStat> buildCategoryStats(const std::vector<Record>& records, int year, int month);
}