#pragma once

#include <string>
#include <vector>
#include <optional>
#include "record.h"
#include "budget.h"
#include "report.h"

namespace ledger {
    struct BudgetStatus {
        bool hasBudget = false;
        double budget = 0.0;
        double usedExpense = 0.0;
        double ratio = 0.0; // used/budget
        double over = 0.0; // max(used-budget,0)
    };

    class FinanceApp {
        public:
        // 构造函数
        explicit FinanceApp (
            std::string recordsFile = "./data/records.csv",
            std::string budgetsFile = "./data/budgets.csv");

        bool load();
        bool save() const;

        // 记录操作
        int addRecord(const Record& r); // returns id
        bool deleteRecord(int id);
        std::optional<Record> findRecord(int id) const;
        const std::vector<Record>& allRecords() const;
        std::vector<Record> listRecordsForMonth(int year, int month) const;

        // 报告生成
        MonthlySummary monthlyReport(int year, int month) const;
        std::vector<CategoryStat> categoryStats(int year, int month) const;

        // 预算管理
        void setBudget(int year, int month, double amount);
        std::optional<Budget> getBudget(int year, int month) const;
        BudgetStatus budgetStatus(int year, int month) const;

        private:
        std::vector<Record> records_;
        std::vector<Budget> budgets_;
        std::string recordsFile_;
        std::string budgetsFile_;

        int nextId_{1};

        void recalcNextId();

        double totalExpenseForMonth(int year, int month) const;
    };
}