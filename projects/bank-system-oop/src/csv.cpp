#include "csv.hpp"

namespace bank {

std::string csvField(const std::string& text) {
    if (text.find_first_of(",\"\r\n") == std::string::npos) return text;
    std::string out = "\"";
    for (char c : text) {
        if (c == '"') out += '"';
        out += c;
    }
    out += '"';
    return out;
}

std::string statementCsv(const Account& account) {
    std::string out = "memo,amount,balance\n";
    for (const auto& t : account.history())
        out += csvField(t.memo) + "," + formatMoney(t.amount) + "," + formatMoney(t.balanceAfter) + "\n";
    return out;
}

}  // namespace bank
