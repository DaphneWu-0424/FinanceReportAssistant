#include "ledger/cli.h"
#include "ledger/json_min.h"
#include "ledger/types.h"
#include <iostream>
#include <iomanip>
#include <sstream>
#include <limits>
#include <cctype>
#include <filesystem>

namespace ledger::cli {
namespace {

std::string jsonOk(const std::string& msg) {
    std::ostringstream os;
    os << "{\"ok\":true,\"message\":\"" << json_min::escapeString(msg) << "\"}";
    return os.str();
}
std::string jsonErr(const std::string& msg) {
    std::ostringstream os;
    os << "{\"ok\":false,\"error\":\"" << json_min::escapeString(msg) << "\"}";
    return os.str();
}

bool readIntLine(const std::string& prompt, int& out) {
    std::cout << prompt;
    std::string line;
    if (!std::getline(std::cin, line)) return false;
    try { out = std::stoi(line); return true; } catch (...) { return false; }
}

bool readDoubleLine(const std::string& prompt, double& out) {
    std::cout << prompt;
    std::string line;
    if (!std::getline(std::cin, line)) return false;
    try { out = std::stod(line); return true; } catch (...) { return false; }
}

std::string readLine(const std::string& prompt) {
    std::cout << prompt;
    std::string s;
    std::getline(std::cin, s);
    return s;
}

void printRecord(const Record& r) {
    std::cout << "ID=" << r.id
              << " date=" << formatDate(r.date)
              << " type=" << toString(r.type)
              << " category=" << r.category
              << " amount=" << r.amount
              << " note=" << r.note
              << "\n";
}

void interactiveAddRecord(FinanceApp& app) {
    Record r;
    if (!readIntLine("Year: ", r.date.year)) { std::cout << "Invalid input\n"; return; }
    if (!readIntLine("Month: ", r.date.month)) { std::cout << "Invalid input\n"; return; }
    if (!readIntLine("Day: ", r.date.day)) { std::cout << "Invalid input\n"; return; }
    if (!isValidDate(r.date)) { std::cout << "Invalid date\n"; return; }

    int t = 0;
    if (!readIntLine("Type (0=expense, 1=income): ", t)) { std::cout << "Invalid input\n"; return; }
    r.type = (t == 1) ? RecordType::Income : RecordType::Expense;

    r.category = readLine("Category (e.g., Food/Transport/Shopping): ");
    if (!readDoubleLine("Amount: ", r.amount)) { std::cout << "Invalid input\n"; return; }
    r.note = readLine("Note (optional): ");

    int id = app.addRecord(r);
    std::cout << "[OK] Record added. ID=" << id << "\n";

    if (r.type == RecordType::Expense) {
        auto bs = app.budgetStatus(r.date.year, r.date.month);
        if (bs.hasBudget && bs.budget > 0.0) {
            if (bs.over > 0.0) {
                std::cout << "[WARN] Over budget by: " << bs.over << "\n";
            } else if (bs.ratio >= 0.8) {
                std::cout << "[INFO] Budget used: " << (bs.ratio * 100.0) << "%\n";
            }
        }
    }
}

void interactiveMonthlyReport(FinanceApp& app) {
    int y=0, m=0;
    if (!readIntLine("Year: ", y) || !readIntLine("Month: ", m)) { std::cout << "Invalid input\n"; return; }

    auto s = app.monthlyReport(y, m);
    std::cout << "----- Monthly Report: " << y << "-" << std::setw(2) << std::setfill('0') << m << " -----\n";
    std::cout << "Total income : " << s.totalIncome << "\n";
    std::cout << "Total expense: " << s.totalExpense << "\n";
    std::cout << "Balance      : " << s.balance << "\n\n";

    std::cout << "Expense by category:\n";
    for (const auto& cs : s.expenseByCategory) {
        std::cout << "  " << std::setw(12) << std::left << cs.category
                  << " : " << cs.totalAmount << "\n";
    }
    std::cout << std::right << std::setfill(' ');
}

void interactiveSetBudget(FinanceApp& app) {
    int y=0, m=0;
    double amt=0.0;
    if (!readIntLine("Year: ", y) || !readIntLine("Month: ", m) || !readDoubleLine("Expense budget: ", amt)) {
        std::cout << "Invalid input\n"; return;
    }
    app.setBudget(y, m, amt);
    std::cout << "[OK] Budget set.\n";
}

void interactiveBudgetStatus(FinanceApp& app) {
    int y=0, m=0;
    if (!readIntLine("Year: ", y) || !readIntLine("Month: ", m)) { std::cout << "Invalid input\n"; return; }

    auto bs = app.budgetStatus(y, m);
    if (!bs.hasBudget) {
        std::cout << "No budget set for this month.\n";
        std::cout << "Expense used: " << bs.usedExpense << "\n";
        return;
    }

    std::cout << "Budget      : " << bs.budget << "\n";
    std::cout << "Expense used : " << bs.usedExpense << "\n";
    if (bs.budget > 0.0) std::cout << "Usage ratio : " << (bs.ratio * 100.0) << "%\n";
    if (bs.over > 0.0) std::cout << "[WARN] Over budget by: " << bs.over << "\n";
}

std::string jsonMonthlySummary(const MonthlySummary& s) {
    std::ostringstream os;
    os << "{"
       << "\"year\":" << s.year << ","
       << "\"month\":" << s.month << ","
       << "\"totalIncome\":" << s.totalIncome << ","
       << "\"totalExpense\":" << s.totalExpense << ","
       << "\"balance\":" << s.balance << ","
       << "\"expenseByCategory\":[";
    for (size_t i=0;i<s.expenseByCategory.size();++i) {
        if (i) os << ",";
        const auto& cs = s.expenseByCategory[i];
        os << "{"
           << "\"category\":\"" << json_min::escapeString(cs.category) << "\","
           << "\"amount\":" << cs.totalAmount
           << "}";
    }
    os << "]}";
    return os.str();
}

std::string jsonCategoryStats(const std::vector<CategoryStat>& v, int year, int month) {
    std::ostringstream os;
    os << "{"
       << "\"year\":" << year << ","
       << "\"month\":" << month << ","
       << "\"stats\":[";
    for (size_t i=0;i<v.size();++i) {
        if (i) os << ",";
        os << "{"
           << "\"category\":\"" << json_min::escapeString(v[i].category) << "\","
           << "\"amount\":" << v[i].totalAmount
           << "}";
    }
    os << "]}";
    return os.str();
}

std::string jsonBudgetStatus(const BudgetStatus& bs, int year, int month) {
    std::ostringstream os;
    os << "{"
       << "\"ok\":true,"
       << "\"year\":" << year << ","
       << "\"month\":" << month << ","
       << "\"hasBudget\":" << (bs.hasBudget ? "true" : "false") << ","
       << "\"budget\":" << bs.budget << ","
       << "\"usedExpense\":" << bs.usedExpense << ","
       << "\"ratio\":" << bs.ratio << ","
       << "\"over\":" << bs.over
       << "}";
    return os.str();
}

std::string trim(const std::string& s) {
    size_t b = 0, e = s.size();
    while (b < e && std::isspace(static_cast<unsigned char>(s[b]))) ++b;
    while (e > b && std::isspace(static_cast<unsigned char>(s[e-1]))) --e;
    return s.substr(b, e-b);
}

} // namespace

int runInteractive(FinanceApp& app) {
    std::cout << "[INFO] Personal Finance Ledger\n";
    std::cout << "[INFO] Data dir: ./data\n";

    while (true) {
        std::cout << "\n==============================\n"
                  << " Personal Finance Ledger (CLI)\n"
                  << "==============================\n"
                  << "1) Add record (income/expense)\n"
                  << "2) Monthly report\n"
                  << "3) List all records\n"
                  << "4) Set monthly budget (expense)\n"
                  << "5) Budget status\n"
                  << "6) Delete record by ID\n"
                  << "0) Exit\n"
                  << "Select: ";

        std::string line;
        if (!std::getline(std::cin, line)) return 0;
        int choice = -1;
        try { choice = std::stoi(line); } catch (...) { choice = -1; }

        if (choice == 0) return 0;
        if (choice == 1) interactiveAddRecord(app);
        else if (choice == 2) interactiveMonthlyReport(app);
        else if (choice == 3) {
            const auto& all = app.allRecords();
            if (all.empty()) std::cout << "(no records)\n";
            for (const auto& r : all) printRecord(r);
        }
        else if (choice == 4) interactiveSetBudget(app);
        else if (choice == 5) interactiveBudgetStatus(app);
        else if (choice == 6) {
            int id=0;
            if (!readIntLine("ID to delete: ", id)) { std::cout << "Invalid input\n"; continue; }
            bool ok = app.deleteRecord(id);
            std::cout << (ok ? "[OK] Deleted.\n" : "[INFO] Not found.\n");
        }
        else {
            std::cout << "Invalid option\n";
        }
    }
}

int runRpc(FinanceApp& app) {
    // Protocol: one request per line, one JSON response per line.
    // Request format: <command> <args...>
    // Examples:
    // add-record {"date":"2025-12-14","type":"expense","amount":120,"category":"Food","note":"Dinner"}
    // monthly-report 2025 12
    // set-budget 2025 12 3000

    std::string line;
    while (std::getline(std::cin, line)) {
        line = trim(line);
        if (line.empty()) continue;

        // split first token as cmd
        std::string cmd;
        std::string rest;
        {
            std::istringstream iss(line);
            iss >> cmd;
            std::getline(iss, rest);
            rest = trim(rest);
        }

        if (cmd == "ping") {
            std::cout << "{\"ok\":true,\"message\":\"pong\"}\n";
            continue;
        }

        if (cmd == "add-record") {
            // rest must be JSON object
            auto objOpt = json_min::parseObject(rest);
            if (!objOpt) { std::cout << jsonErr("invalid json") << "\n"; continue; }
            auto& obj = *objOpt;

            auto dateStr = json_min::getString(obj, "date");
            auto typeStr = json_min::getString(obj, "type");
            auto amount  = json_min::getNumber(obj, "amount");
            auto catStr  = json_min::getString(obj, "category");
            auto noteStr = json_min::getString(obj, "note");

            if (!dateStr || !typeStr || !amount || !catStr) {
                std::cout << jsonErr("missing fields: date,type,amount,category") << "\n";
                continue;
            }

            auto d = parseDateYearMonthDay(*dateStr);
            auto t = parseRecordType(*typeStr);
            if (!d) { std::cout << jsonErr("bad date (expected YYYY-MM-DD)") << "\n"; continue; }
            if (!t) { std::cout << jsonErr("bad type (income/expense)") << "\n"; continue; }

            Record r;
            r.date = *d;
            r.type = *t;
            r.amount = *amount;
            r.category = *catStr;
            r.note = noteStr.value_or("");

            int id = app.addRecord(r);
            std::ostringstream os;
            os << "{\"ok\":true,\"id\":" << id << "}";
            std::cout << os.str() << "\n";
            continue;
        }

        if (cmd == "delete-record") {
            try {
                int id = std::stoi(rest);
                bool ok = app.deleteRecord(id);
                std::cout << (ok ? jsonOk("deleted") : jsonErr("not found")) << "\n";
            } catch (...) {
                std::cout << jsonErr("usage: delete-record <id>") << "\n";
            }
            continue;
        }

        if (cmd == "monthly-report") {
            int y=0,m=0;
            try {
                std::istringstream iss(rest);
                iss >> y >> m;
                if (!iss) throw 1;
                auto s = app.monthlyReport(y, m);
                std::cout << jsonMonthlySummary(s) << "\n";
            } catch (...) {
                std::cout << jsonErr("usage: monthly-report <year> <month>") << "\n";
            }
            continue;
        }

        if (cmd == "category-stats") {
            int y=0,m=0;
            try {
                std::istringstream iss(rest);
                iss >> y >> m;
                if (!iss) throw 1;
                auto v = app.categoryStats(y, m);
                std::cout << jsonCategoryStats(v, y, m) << "\n";
            } catch (...) {
                std::cout << jsonErr("usage: category-stats <year> <month>") << "\n";
            }
            continue;
        }

        if (cmd == "set-budget") {
            int y=0,m=0;
            double amt=0;
            try {
                std::istringstream iss(rest);
                iss >> y >> m >> amt;
                if (!iss) throw 1;
                app.setBudget(y, m, amt);
                std::cout << jsonOk("budget set") << "\n";
            } catch (...) {
                std::cout << jsonErr("usage: set-budget <year> <month> <amount>") << "\n";
            }
            continue;
        }

        if (cmd == "get-budget") {
            int y=0,m=0;
            try {
                std::istringstream iss(rest);
                iss >> y >> m;
                if (!iss) throw 1;
                auto b = app.getBudget(y, m);
                if (!b) {
                    std::cout << "{\"ok\":false,\"error\":\"no budget\"}\n";
                } else {
                    std::ostringstream os;
                    os << "{\"ok\":true,\"year\":" << y << ",\"month\":" << m
                       << ",\"totalBudget\":" << b->totalBudget << "}";
                    std::cout << os.str() << "\n";
                }
            } catch (...) {
                std::cout << jsonErr("usage: get-budget <year> <month>") << "\n";
            }
            continue;
        }

        if (cmd == "budget-status") {
            int y=0,m=0;
            try {
                std::istringstream iss(rest);
                iss >> y >> m;
                if (!iss) throw 1;
                auto bs = app.budgetStatus(y, m);
                std::cout << jsonBudgetStatus(bs, y, m) << "\n";
            } catch (...) {
                std::cout << jsonErr("usage: budget-status <year> <month>") << "\n";
            }
            continue;
        }

        if (cmd == "list-records") {
            int y=0,m=0;
            try {
                std::istringstream iss(rest);
                iss >> y >> m;
                if (!iss) throw 1;
                auto list = app.listRecordsForMonth(y, m);
                std::ostringstream os;
                os << "{\"ok\":true,\"year\":" << y << ",\"month\":" << m << ",\"records\":[";
                for (size_t i=0;i<list.size();++i) {
                    if (i) os << ",";
                    const auto& r = list[i];
                    os << "{"
                       << "\"id\":" << r.id << ","
                       << "\"date\":\"" << json_min::escapeString(formatDate(r.date)) << "\","
                       << "\"type\":\"" << json_min::escapeString(toString(r.type)) << "\","
                       << "\"category\":\"" << json_min::escapeString(r.category) << "\","
                       << "\"amount\":" << r.amount << ","
                       << "\"note\":\"" << json_min::escapeString(r.note) << "\""
                       << "}";
                }
                os << "]}";
                std::cout << os.str() << "\n";
            } catch (...) {
                std::cout << jsonErr("usage: list-records <year> <month>") << "\n";
            }
            continue;
        }
        if (cmd == "debug-path") {
            namespace fs = std::filesystem;

            std::string cwd = fs::current_path().string();

            // 注意：这里我直接把 FinanceApp 默认的相对路径也给你算出来
            // 如果你想看“FinanceApp 实际使用的 recordsFile_”，需要在 FinanceApp 里加 getter
            std::string recordsRel = "./data/records.csv";
            std::string budgetsRel = "./data/budgets.csv";
            
            std::ostringstream os;
            os << "{"
               << "\"ok\":true,"
               << "\"cwd\":\"" << json_min::escapeString(fs::current_path().string()) << "\","
               << "\"recordsFile\":\"" << json_min::escapeString(fs::absolute("./data/records.csv").string()) << "\","
               << "\"budgetsFile\":\"" << json_min::escapeString(fs::absolute("./data/budgets.csv").string()) << "\","
               << "\"recordsExists\":" << (fs::exists("./data/records.csv") ? "true":"false") << ","
               << "\"budgetsExists\":" << (fs::exists("./data/budgets.csv") ? "true":"false")
               << "}";
            std::cout << os.str() << "\n";
            continue;
        }

        std::cout << jsonErr("unknown command") << "\n";
    }
    return 0;

    
}

} // namespace ledger::cli
