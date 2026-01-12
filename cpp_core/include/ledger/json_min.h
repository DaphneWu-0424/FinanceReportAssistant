#include <string>
#include <unordered_map>
#include <optional>

namespace ledger::json_min {
    // parses a flat object: {"k":"v","n":123,"b":true,"x":null}
    // 返回一个可选的哈希表，这个map的键是string，值也是string
    std::optional<std::unordered_map<std::string, std::string>> parseObject(const std::string& s);

    std::optional<std::string> getString(const std::unordered_map<std::string, std::string>& obj,
        const std::string& key);

    std::optional<double> getNumber(const std::unordered_map<std::string, std::string>& obj,
    const std::string& key);

    std::string escapeString(const std::string& s);
}