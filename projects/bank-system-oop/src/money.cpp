#include "money.hpp"

#include <cctype>
#include <limits>
#include <stdexcept>

namespace bank {

Cents parseMoney(const std::string& text) {
    std::size_t i = 0;
    bool negative = false;
    if (i < text.size() && text[i] == '-') { negative = true; ++i; }
    if (i >= text.size() || !std::isdigit(static_cast<unsigned char>(text[i])))
        throw std::invalid_argument("invalid amount: '" + text + "'");

    const Cents limit = std::numeric_limits<Cents>::max() / 1000;
    Cents whole = 0;
    while (i < text.size() && std::isdigit(static_cast<unsigned char>(text[i]))) {
        whole = whole * 10 + (text[i++] - '0');
        if (whole > limit) throw std::invalid_argument("amount too large: '" + text + "'");
    }
    Cents frac = 0;
    if (i < text.size() && text[i] == '.') {
        ++i;
        int digits = 0;
        while (i < text.size() && std::isdigit(static_cast<unsigned char>(text[i]))) {
            if (++digits > 2) throw std::invalid_argument("too many decimals: '" + text + "'");
            frac = frac * 10 + (text[i++] - '0');
        }
        if (digits == 0) throw std::invalid_argument("invalid amount: '" + text + "'");
        if (digits == 1) frac *= 10;
    }
    if (i != text.size()) throw std::invalid_argument("invalid amount: '" + text + "'");
    Cents total = whole * 100 + frac;
    return negative ? -total : total;
}

std::string formatMoney(Cents amount) {
    std::string sign = amount < 0 ? "-" : "";
    // Work in unsigned to handle the most negative value safely.
    unsigned long long a = amount < 0 ? 0ULL - static_cast<unsigned long long>(amount)
                                      : static_cast<unsigned long long>(amount);
    std::string frac = std::to_string(a % 100);
    if (frac.size() < 2) frac = "0" + frac;
    return sign + std::to_string(a / 100) + "." + frac;
}

}  // namespace bank
