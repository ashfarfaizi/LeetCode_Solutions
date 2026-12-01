#include "account.hpp"

#include <utility>

namespace bank {

Account::Account(int id, std::string owner) : id_(id), owner_(std::move(owner)) {
    if (owner_.empty()) throw std::invalid_argument("owner name must not be empty");
}

void Account::deposit(Cents amount) {
    if (amount <= 0) throw std::invalid_argument("deposit amount must be positive");
    adjust(amount);
}

void Account::withdraw(Cents amount) {
    if (amount <= 0) throw std::invalid_argument("withdrawal amount must be positive");
    if (balance_ - amount < minimumBalance())
        throw InsufficientFunds("insufficient funds in account " + std::to_string(id_));
    adjust(-amount);
}

CheckingAccount::CheckingAccount(int id, std::string owner, Cents overdraftLimit)
    : Account(id, std::move(owner)), overdraftLimit_(overdraftLimit) {
    if (overdraftLimit_ < 0) throw std::invalid_argument("overdraft limit must not be negative");
}

SavingsAccount::SavingsAccount(int id, std::string owner, int annualRateBps)
    : Account(id, std::move(owner)), annualRateBps_(annualRateBps) {
    if (annualRateBps_ < 0 || annualRateBps_ > 10000)
        throw std::invalid_argument("interest rate must be between 0% and 100%");
}

Cents SavingsAccount::applyMonthlyInterest() {
    if (balance() <= 0) return 0;
    // balance * bps / 10000 / 12, rounded half up, in integer arithmetic.
    const Cents denom = 10000 * 12;
    Cents interest = (balance() * annualRateBps_ + denom / 2) / denom;
    if (interest > 0) adjust(interest);
    return interest;
}

}  // namespace bank
