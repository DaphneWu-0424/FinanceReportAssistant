#include "ledger/finance_app.h"
#include "ledger/storage.h"
#include <algorithm>
#include <iostream>

namespace ledger {

FinanceApp::FinanceApp(std::string recordsFile, std::string budgetsFile)
    : recordsFile_(std::move(recordsFile)), budgetsFile_(std::move(budgetsFile)) {}

bool FinanceApp::load() {
    bool ok1 = loadRecordsCsv(recordsFile_, records_);
    bool ok2 = loadBudgetsCsv(budgetsFile_, budgets_);
    recalcNextId();
    return ok1 || ok2;
}

bool FinanceApp::save() const {
    bool ok1 = saveRecordsCsv(recordsFile_, records_);
    bool ok2 = saveBudgetsCsv(budgetsFile_, budgets_);
    std::cerr << "[SAVE] records=" << ok1 << " file=" << recordsFile_ << "\n";
    std::cerr << "[SAVE] budgets=" << ok2 << " file=" << budgetsFile_ << "\n";
    return ok1 && ok2;
}

void FinanceApp::recalcNextId() {
    int maxId = 0;
    for (const auto& r : records_) maxId = std::max(maxId, r.id);
    nextId_ = maxId + 1;
}

int FinanceApp::addRecord(const Record& r) {
    Record copy = r;
    if (copy.id == 0) copy.id = nextId_++;
    records_.push_back(copy);
    save();
    return copy.id;
}

bool FinanceApp::deleteRecord(int id) {
    auto it = std::remove_if(records_.begin(), records_.end(),
                             [&](const Record& r){ return r.id == id; });
    if (it == records_.end()) return false;
    records_.erase(it, records_.end());
    save();
    return true;
}

std::optional<Record> FinanceApp::findRecord(int id) const {
    for (const auto& r : records_) if (r.id == id) return r;
    return std::nullopt;
}

const std::vector<Record>& FinanceApp::allRecords() const {
    return records_;
}

std::vector<Record> FinanceApp::listRecordsForMonth(int year, int month) const {
    std::vector<Record> res;
    for (const auto& r : records_) {
        if (r.date.year == year && r.date.month == month) res.push_back(r);
    }
    std::sort(res.begin(), res.end(), [](const Record& a, const Record& b){
        if (a.date.year != b.date.year) return a.date.year < b.date.year;
        if (a.date.month != b.date.month) return a.date.month < b.date.month;
        if (a.date.day != b.date.day) return a.date.day < b.date.day;
        return a.id < b.id;
    });
    return res;
}

MonthlySummary FinanceApp::monthlyReport(int year, int month) const {
    return buildMonthlySummary(records_, year, month);
}

std::vector<CategoryStat> FinanceApp::categoryStats(int year, int month) const {
    return buildCategoryStats(records_, year, month);
}

void FinanceApp::setBudget(int year, int month, double amount) {
    for (auto& b : budgets_) {
        if (b.year == year && b.month == month) {
            b.totalBudget = amount;
            return;
        }
    }
    budgets_.push_back(Budget{year, month, amount});
    save();
}

std::optional<Budget> FinanceApp::getBudget(int year, int month) const {
    for (const auto& b : budgets_) {
        if (b.year == year && b.month == month) return b;
    }
    return std::nullopt;
}

double FinanceApp::totalExpenseForMonth(int year, int month) const {
    double total = 0.0;
    for (const auto& r : records_) {
        if (r.date.year == year && r.date.month == month && r.type == RecordType::Expense)
            total += r.amount;
    }
    return total;
}

BudgetStatus FinanceApp::budgetStatus(int year, int month) const {
    BudgetStatus s;
    s.usedExpense = totalExpenseForMonth(year, month);

    auto b = getBudget(year, month);
    if (!b) {
        s.hasBudget = false;
        return s;
    }

    s.hasBudget = true;
    s.budget = b->totalBudget;
    if (s.budget > 0.0) s.ratio = s.usedExpense / s.budget;
    if (s.usedExpense > s.budget) s.over = s.usedExpense - s.budget;
    return s;
}

} // namespace ledger
