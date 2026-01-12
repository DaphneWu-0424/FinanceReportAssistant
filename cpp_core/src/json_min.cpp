#include "ledger/json_min.h"
#include <cctype>
#include <cstdlib>

namespace ledger::json_min {

static void skipWs(const std::string& s, size_t& i) {
    while (i < s.size() && std::isspace(static_cast<unsigned char>(s[i]))) ++i;
}

static bool consume(const std::string& s, size_t& i, char c) {
    skipWs(s, i);
    if (i < s.size() && s[i] == c) { ++i; return true; }
    return false;
}

static std::optional<std::string> parseString(const std::string& s, size_t& i) {
    skipWs(s, i);
    if (i >= s.size() || s[i] != '"') return std::nullopt;
    ++i;
    std::string out;
    while (i < s.size()) {
        char c = s[i++];
        if (c == '"') return out;
        if (c == '\\') {
            if (i >= s.size()) return std::nullopt;
            char e = s[i++];
            switch (e) {
                case '"': out.push_back('"'); break;
                case '\\': out.push_back('\\'); break;
                case 'n': out.push_back('\n'); break;
                case 'r': out.push_back('\r'); break;
                case 't': out.push_back('\t'); break;
                default: out.push_back(e); break;
            }
        } else {
            out.push_back(c);
        }
    }
    return std::nullopt;
}

static std::optional<std::string> parseRawValue(const std::string& s, size_t& i) {
    skipWs(s, i);
    if (i >= s.size()) return std::nullopt;

    if (s[i] == '"') {
        auto str = parseString(s, i);
        if (!str) return std::nullopt;
        return std::string("\"") + *str + "\"";
    }

    size_t start = i;
    while (i < s.size() && s[i] != ',' && s[i] != '}' &&
           !std::isspace(static_cast<unsigned char>(s[i]))) ++i;
    if (start == i) return std::nullopt;
    return s.substr(start, i - start);
}

std::optional<std::unordered_map<std::string, std::string>> parseObject(const std::string& s) {
    size_t i = 0;
    if (!consume(s, i, '{')) return std::nullopt;

    std::unordered_map<std::string, std::string> obj;

    skipWs(s, i);
    if (consume(s, i, '}')) return obj;

    while (i < s.size()) {
        auto key = parseString(s, i);
        if (!key) return std::nullopt;
        if (!consume(s, i, ':')) return std::nullopt;

        auto val = parseRawValue(s, i);
        if (!val) return std::nullopt;

        obj[*key] = *val;

        skipWs(s, i);
        if (consume(s, i, ',')) continue;
        if (consume(s, i, '}')) return obj;
        return std::nullopt;
    }
    return std::nullopt;
}

std::optional<std::string> getString(const std::unordered_map<std::string, std::string>& obj,
                                     const std::string& key) {
    auto it = obj.find(key);
    if (it == obj.end()) return std::nullopt;
    const std::string& v = it->second;
    if (v.size() >= 2 && v.front() == '"' && v.back() == '"') {
        return v.substr(1, v.size() - 2);
    }
    return v;
}

std::optional<double> getNumber(const std::unordered_map<std::string, std::string>& obj,
                                const std::string& key) {
    auto it = obj.find(key);
    if (it == obj.end()) return std::nullopt;
    const std::string& v = it->second;
    char* endp = nullptr;
    double x = std::strtod(v.c_str(), &endp);
    if (endp == v.c_str()) return std::nullopt;
    return x;
}

std::string escapeString(const std::string& s) {
    std::string out;
    out.reserve(s.size() + 8);
    for (char c : s) {
        switch (c) {
            case '\\': out += "\\\\"; break;
            case '"': out += "\\\""; break;
            case '\n': out += "\\n"; break;
            case '\r': out += "\\r"; break;
            case '\t': out += "\\t"; break;
            default: out.push_back(c); break;
        }
    }
    return out;
}

} // namespace ledger::json_min
