#pragma once
// CSV export of account data (RFC 4180 style quoting).

#include "account.hpp"

#include <string>

namespace bank {

// Quotes a field if it contains a comma, double quote, CR or LF; embedded
// quotes are doubled. Other fields are returned unchanged.
std::string csvField(const std::string& text);

// An account's history as CSV: a header line "memo,amount,balance" followed
// by one line per transaction, amounts formatted like formatMoney(). Lines
// end with "\n".
std::string statementCsv(const Account& account);

}  // namespace bank
