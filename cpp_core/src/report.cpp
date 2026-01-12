#include "ledger/report.h"
#include <map>
#include <algorithm>

namespace ledger {
    MonthlySummary buildMonthlySummary(const std::vector<Record>& records, int year, int month){
        MonthlySummary s;
        s.year = year;
        s.month = month;

        std::map<std::string, double> expenseCat;

        for (const auto& r : records) { // for (const 元素类型& 元素变量名 : 容器) 
            if (r.date.year != year || r.date.month != month) continue;
            if (r.type == RecordType::Income) s.totalIncome += r.amount;
            else {
                s.totalExpense += r.amount;
                expenseCat[r.category] += r.amount;
            }
        }

        s.balance = s.totalIncome - s.totalExpense;

        for (const auto& kv : expenseCat) {
            s.expenseByCategory.push_back(CategoryStat{kv.first, kv.second});
        }

        std::sort(s.expenseByCategory.begin(), s.expenseByCategory.end(),
                [](const CategoryStat& a, const CategoryStat& b){
                    return a.totalAmount > b.totalAmount;
                });
        return s;
    }

    std::vector<CategoryStat> buildCategoryStats(const std::vector<Record>& records, int year, int month) {
        std::map<std::string, double> expenseCat;
        for (const auto& r : records) {
            if (r.date.year != year || r.date.month != month) continue;
            if (r.type == RecordType::Expense) expenseCat[r.category] += r.amount;
        }
    
        std::vector<CategoryStat> res;
        for (const auto& kv : expenseCat) res.push_back(CategoryStat{kv.first, kv.second});
    
        std::sort(res.begin(), res.end(),
                  [](const CategoryStat& a, const CategoryStat& b){
                      return a.totalAmount > b.totalAmount;
                  });
        return res;
    }
}