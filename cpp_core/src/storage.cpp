#include "ledger/storage.h"
#include <fstream>
#include <sstream>
#include <iostream>
#include <vector>
#include <filesystem>

namespace ledger {
namespace {

std::string csvEscape(const std::string& s) {
    bool needQuotes = false;
    for (char c : s) {
        if (c == ',' || c == '"' || c == '\n' || c == '\r') { needQuotes = true; break; }
    }
    if (!needQuotes) return s;

    std::string out = "\"";
    for (char c : s) {
        if (c == '"') out += "\"\"";
        else out += c;
    }
    out += "\"";
    return out;
}

// Parse a CSV row from stream, supporting quoted fields with embedded newlines.
// Returns false on EOF with no data.
bool readCsvRow(std::istream& in, std::vector<std::string>& fields) {
    fields.clear();

    std::string cur;
    bool inQuotes = false;
    bool sawAny = false;

    while (true) {
        int x = in.get();
        if (x == EOF) {
            if (!sawAny) return false;
            // finalize last field
            fields.push_back(cur);
            return !inQuotes; // if still inQuotes => malformed
        }

        sawAny = true;
        char c = static_cast<char>(x);

        if (inQuotes) {
            if (c == '"') {
                int peek = in.peek();
                if (peek == '"') { // escaped quote
                    in.get();
                    cur.push_back('"');
                } else {
                    inQuotes = false;
                }
            } else {
                cur.push_back(c);
            }
        } else {
            if (c == '"') {
                inQuotes = true;
            } else if (c == ',') {
                fields.push_back(cur);
                cur.clear();
            } else if (c == '\n') {
                fields.push_back(cur);
                return true;
            } else if (c == '\r') {
                // handle \r\n
                if (in.peek() == '\n') in.get();
                fields.push_back(cur);
                return true;
            } else {
                cur.push_back(c);
            }
        }
    }
}

void ensureParentDir(const std::string& filename) {
    try {
        std::filesystem::path p(filename);
        auto parent = p.parent_path();
        if (!parent.empty()) std::filesystem::create_directories(parent);
    } catch (...) {
        // ignore
    }
}

} // namespace

bool loadRecordsCsv(const std::string& filename, std::vector<Record>& out) {
    std::ifstream in(filename, std::ios::binary);
    if (!in.is_open()) return false;

    out.clear();
    std::vector<std::string> f;

    while (readCsvRow(in, f)) {
        if (f.empty() || (f.size() == 1 && f[0].empty())) continue;
        if (f.size() < 8) {
            std::cerr << "[WARN] records.csv: malformed row (need 8 fields)\n";
            continue;
        }

        Record r;
        try {
            r.id = std::stoi(f[0]);
            r.date.year  = std::stoi(f[1]);
            r.date.month = std::stoi(f[2]);
            r.date.day   = std::stoi(f[3]);
            int t = std::stoi(f[4]);
            r.type = (t == 1) ? RecordType::Income : RecordType::Expense;
            r.category = f[5];
            r.amount = std::stod(f[6]);
            r.note = f[7];
        } catch (...) {
            std::cerr << "[WARN] records.csv: failed to convert row fields\n";
            continue;
        }
        out.push_back(std::move(r));
    }
    return true;
}

bool saveRecordsCsv(const std::string& filename, const std::vector<Record>& records) {
    ensureParentDir(filename);

    std::ofstream out(filename, std::ios::binary);
    if (!out.is_open()) {
        std::cerr << "[ERROR] Cannot write: " << filename << "\n";
        return false;
    }

    for (const auto& r : records) {
        int typeInt = (r.type == RecordType::Income) ? 1 : 0;
        out << r.id << ","
            << r.date.year << ","
            << r.date.month << ","
            << r.date.day << ","
            << typeInt << ","
            << csvEscape(r.category) << ","
            << r.amount << ","
            << csvEscape(r.note)
            << "\n";
    }
    return true;
}

bool loadBudgetsCsv(const std::string& filename, std::vector<Budget>& out) {
    std::ifstream in(filename, std::ios::binary);
    if (!in.is_open()) return false;

    out.clear();
    std::vector<std::string> f;

    while (readCsvRow(in, f)) {
        if (f.empty() || (f.size() == 1 && f[0].empty())) continue;
        if (f.size() < 3) {
            std::cerr << "[WARN] budgets.csv: malformed row (need 3 fields)\n";
            continue;
        }

        try {
            Budget b;
            b.year = std::stoi(f[0]);
            b.month = std::stoi(f[1]);
            b.totalBudget = std::stod(f[2]);
            out.push_back(b);
        } catch (...) {
            std::cerr << "[WARN] budgets.csv: failed to convert row fields\n";
            continue;
        }
    }
    return true;
}

bool saveBudgetsCsv(const std::string& filename, const std::vector<Budget>& budgets) {
    ensureParentDir(filename);

    std::ofstream out(filename, std::ios::binary);
    if (!out.is_open()) {
        std::cerr << "[ERROR] Cannot write: " << filename << "\n";
        return false;
    }
    for (const auto& b : budgets) {
        out << b.year << "," << b.month << "," << b.totalBudget << "\n";
    }
    return true;
}

} // namespace ledger
