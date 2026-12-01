#pragma once
// A single bank account holding a balance in cents.

#include "money.hpp"

#include <stdexcept>
#include <string>

namespace bank {

// Thrown when an operation would take an account below what it allows.
class InsufficientFunds : public std::runtime_error {
public:
    using std::runtime_error::runtime_error;
};

class Account {
public:
    Account(int id, std::string owner);
    virtual ~Account() = default;

    int id() const { return id_; }
    const std::string& owner() const { return owner_; }
    Cents balance() const { return balance_; }

    // Short human-readable kind, e.g. "basic".
    virtual std::string kind() const { return "basic"; }

    // Amount must be positive; throws std::invalid_argument otherwise.
    void deposit(Cents amount);
    // Throws InsufficientFunds if the balance would drop below the minimum
    // this account allows (zero for a basic account).
    void withdraw(Cents amount);

protected:
    // Lowest balance the account may reach. Overridden by account types
    // that allow overdrafts.
    virtual Cents minimumBalance() const { return 0; }
    void adjust(Cents delta) { balance_ += delta; }

private:
    int id_;
    std::string owner_;
    Cents balance_ = 0;
};

// May go negative down to -overdraftLimit.
class CheckingAccount : public Account {
public:
    CheckingAccount(int id, std::string owner, Cents overdraftLimit);
    std::string kind() const override { return "checking"; }
    Cents overdraftLimit() const { return overdraftLimit_; }

protected:
    Cents minimumBalance() const override { return -overdraftLimit_; }

private:
    Cents overdraftLimit_;
};

// Earns interest at an annual rate given in basis points (1 bp = 0.01%).
class SavingsAccount : public Account {
public:
    SavingsAccount(int id, std::string owner, int annualRateBps);
    std::string kind() const override { return "savings"; }
    int annualRateBps() const { return annualRateBps_; }

    // Credits one month of interest (annual rate / 12), rounded half up to
    // the nearest cent, and returns the amount credited. Negative or zero
    // balances earn nothing.
    Cents applyMonthlyInterest();

private:
    int annualRateBps_;
};

}  // namespace bank
