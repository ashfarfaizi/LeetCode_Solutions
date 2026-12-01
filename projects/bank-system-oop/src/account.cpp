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

}  // namespace bank
