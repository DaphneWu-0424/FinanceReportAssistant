#pragma once

#include <string>
#include <optional>

namespace ledger {
    // 所有与账本内的数据结构相关的代码都在这里

    struct Date {
        int year = 0;
        int month = 0;
        int day = 0;
    };

    enum class RecordType {
        Expense = 0, 
        Income = 1
    };

    inline std::string toString(RecordType t){
        // 枚举转字符串
        return (t == RecordType::Income) ? "income" : "expense";
    }

    inline std::optional<RecordType> parseRecordType(const std::string& s){
        if (s == "income") return RecordType::Income;
        if (s == "expense") return RecordType::Expense;
        return std::nullopt;
    }

    inline bool isValidDate(const Date& d){
        if (d.year < 1900 || d.year > 3000) return false;
        if (d.month < 1 || d.month > 12) return false;
        if (d.day < 1 || d.day > 31) return false;
        return true;
    }

    inline std::optional<Date> parseDateYearMonthDay(const std::string& s){
        // 字符串解析日期，要求严格格式：YYYY-MM-DD
        if (s.size() != 10 || s[4] != '-' || s[7] != '-') return std::nullopt;
        try {
            Date d;
            d.year = std::stoi(s.substr(0, 4)); // s.substr(pos, count), 提取子字符串, stoi将字符串转换为整数
            d.month = std::stoi(s.substr(5,2));
            d.day = std::stoi(s.substr(8,2));
            if (!isValidDate(d)) return std::nullopt;
            return d;
        } catch (...){
            return std::nullopt;
        }
    }

    inline std::string formatDate(const Date& d) {
        // 将Date结构体格式化为标准的YYYY-MM-DD字符串格式， Date{2025,12,15} -> "2025-12-15", 个位的自动补零
        auto two = [](int x){ return (x < 10) ? ("0" + std::to_string(x)) : std::to_string(x); };
        return std::to_string(d.year) + "-" + two(d.month) + "-" + two(d.day);
    }


}