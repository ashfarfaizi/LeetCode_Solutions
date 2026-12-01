#pragma once
// Money is stored as a whole number of cents to avoid floating-point
// rounding errors. Helpers convert to and from "123.45" style strings.

#include <cstdint>
#include <string>

namespace bank {

using Cents = std::int64_t;

// Parses "12", "12.3" or "12.34" (optionally with a leading '-').
// Throws std::invalid_argument on anything else, including more than two
// decimal places.
Cents parseMoney(const std::string& text);

// Formats cents as "12.34" (or "-12.34").
std::string formatMoney(Cents amount);

}  // namespace bank
