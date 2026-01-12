#pragma once

#include <string>
#include <vector>
#include "record.h"
#include "budget.h"

namespace ledger {
    // records.csv: id,year,month,day,type,category,amount,note
    // type: 0=expense, 1=income
    bool loadRecordsCsv(const std::string& filename, std::vector<Record>& out);
    bool saveRecordsCsv(const std::string& filename, const std::vector<Record>& records);

    // budgets.csv: year,month,totalBudget
    bool loadBudgetsCsv(const std::string& filename, std::vector<Budget>& out);
    bool saveBudgetsCsv(const std::string& filename, const std::vector<Budget>& budgets);
}