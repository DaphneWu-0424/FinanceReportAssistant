#pragma once

#include <string>
#include "ledger/types.h"

namespace ledger {
    struct Record {
        int id{0}; // auto-increment
        Date date{};
        RecordType type{RecordType::Expense};
        std::string category;  // e.g., Food/Transport
        double amount{0.0};
        std::string note;      // can contain spaces / UTF-8
    };
}