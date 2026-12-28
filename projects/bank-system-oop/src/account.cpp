#include "account.hpp"

#include <cctype>
#include <utility>

namespace bank {

Account::Account(int id, std::string owner) : id_(id), owner_(std::move(owner)) {
    if (owner_.empty()) throw std::invalid_argument("owner name must not be empty");
}

void Account::setOwner(std::string owner) {
    if (owner.empty()) throw std::invalid_argument("owner name must not be empty");
    owner_ = std::move(owner);
}

void Account::deposit(Cents amount, const std::string& memo) {
    if (amount <= 0) throw std::invalid_argument("deposit amount must be positive");
    adjust(amount, memo);
}

void Account::withdraw(Cents amount, const std::string& memo) {
    if (amount <= 0) throw std::invalid_argument("withdrawal amount must be positive");
    if (!canWithdraw(amount))
        throw InsufficientFunds("insufficient funds in account " + std::to_string(id_));
    adjust(-amount, memo);
}

std::vector<Transaction> Account::searchHistory(const std::string& query) const {
    auto lower = [](std::string s) {
        for (char& c : s) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
        return s;
    };
    const std::string needle = lower(query);
    std::vector<Transaction> out;
    for (const auto& t : history_)
        if (lower(t.memo).find(needle) != std::string::npos) out.push_back(t);
    return out;
}

Cents Account::totalIn() const {
    Cents sum = 0;
    for (const auto& t : history_)
        if (t.amount > 0) sum += t.amount;
    return sum;
}

Cents Account::totalOut() const {
    Cents sum = 0;
    for (const auto& t : history_)
        if (t.amount < 0) sum -= t.amount;
    return sum;
}

Cents Account::lowestBalance() const {
    Cents low = 0;
    for (const auto& t : history_) low = std::min(low, t.balanceAfter);
    return low;
}

Cents Account::highestBalance() const {
    Cents high = 0;
    for (const auto& t : history_) high = std::max(high, t.balanceAfter);
    return high;
}

std::optional<Transaction> Account::largestCredit() const {
    const Transaction* best = nullptr;
    for (const auto& t : history_)
        if (t.amount > 0 && (!best || t.amount > best->amount)) best = &t;
    if (!best) return std::nullopt;
    return *best;
}

std::optional<Transaction> Account::largestDebit() const {
    const Transaction* best = nullptr;
    for (const auto& t : history_)
        if (t.amount < 0 && (!best || t.amount < best->amount)) best = &t;
    if (!best) return std::nullopt;
    return *best;
}

CheckingAccount::CheckingAccount(int id, std::string owner, Cents overdraftLimit)
    : Account(id, std::move(owner)), overdraftLimit_(overdraftLimit) {
    if (overdraftLimit_ < 0) throw std::invalid_argument("overdraft limit must not be negative");
}

void CheckingAccount::setOverdraftLimit(Cents limit) {
    if (limit < 0) throw std::invalid_argument("overdraft limit must not be negative");
    if (balance() < -limit)
        throw std::logic_error("account " + std::to_string(id()) + " is overdrawn by " +
                               formatMoney(-balance()) + ", more than the new limit");
    overdraftLimit_ = limit;
}

namespace {
void checkRate(int annualRateBps) {
    if (annualRateBps < 0 || annualRateBps > 10000)
        throw std::invalid_argument("interest rate must be between 0% and 100%");
}
}  // namespace

SavingsAccount::SavingsAccount(int id, std::string owner, int annualRateBps)
    : Account(id, std::move(owner)), annualRateBps_(annualRateBps) {
    checkRate(annualRateBps_);
}

void SavingsAccount::setAnnualRateBps(int annualRateBps) {
    checkRate(annualRateBps);
    annualRateBps_ = annualRateBps;
}

Cents SavingsAccount::applyMonthlyInterest() {
    if (balance() <= 0) return 0;
    // balance * bps / 10000 / 12, rounded half up, in integer arithmetic.
    const Cents denom = 10000 * 12;
    Cents interest = (balance() * annualRateBps_ + denom / 2) / denom;
    if (interest > 0) adjust(interest, "interest");
    return interest;
}

}  // namespace bank
