#pragma once
// A single bank account holding a balance in cents.

#include "money.hpp"

#include <algorithm>
#include <cstddef>
#include <optional>
#include <stdexcept>
#include <string>
#include <vector>

namespace bank {

// Thrown when an operation would take an account below what it allows.
class InsufficientFunds : public std::runtime_error {
public:
    using std::runtime_error::runtime_error;
};

// One line of an account statement. `amount` is signed: positive for money
// coming in, negative for money going out.
struct Transaction {
    std::string memo;
    Cents amount;
    Cents balanceAfter;
};

class Account {
public:
    Account(int id, std::string owner);
    virtual ~Account() = default;

    int id() const { return id_; }
    const std::string& owner() const { return owner_; }
    // Changes the account holder's name; throws std::invalid_argument if
    // `owner` is empty. The id, balance and history are unaffected.
    void setOwner(std::string owner);
    Cents balance() const { return balance_; }

    // Short human-readable kind, e.g. "basic".
    virtual std::string kind() const { return "basic"; }

    // Amount must be positive; throws std::invalid_argument otherwise.
    // `memo` labels the entry in the account's history.
    void deposit(Cents amount, const std::string& memo = "deposit");
    // Throws InsufficientFunds if the balance would drop below the minimum
    // this account allows (zero for a basic account).
    void withdraw(Cents amount, const std::string& memo = "withdrawal");

    // Most that can be withdrawn right now: the balance plus any unused
    // overdraft. Never negative.
    Cents available() const { return std::max<Cents>(0, balance_ - minimumBalance()); }

    // True if withdraw(amount) would succeed.
    bool canWithdraw(Cents amount) const { return amount > 0 && amount <= available(); }

    // Every successful balance change, oldest first.
    const std::vector<Transaction>& history() const { return history_; }
    // The last `n` entries of history(), oldest first (all of them when the
    // account has fewer than `n`).
    std::vector<Transaction> recentHistory(std::size_t n) const {
        auto first = history_.end() - static_cast<std::ptrdiff_t>(std::min(n, history_.size()));
        return {first, history_.end()};
    }
    // Entries of history() whose memo contains `query`, ignoring ASCII case,
    // oldest first. An empty query matches every entry.
    std::vector<Transaction> searchHistory(const std::string& query) const;
    // Money-flow totals over the whole history: totalIn() sums every credit
    // (deposits, incoming transfers, interest) and totalOut() every debit, as
    // a positive number. balance() == totalIn() - totalOut() always holds.
    Cents totalIn() const;
    Cents totalOut() const;
    // Extremes of the running balance over the account's life, counting the
    // opening balance of zero: lowestBalance() <= min(0, balance()) and
    // highestBalance() >= max(0, balance()). Handy for spotting how deep a
    // checking account has dipped into its overdraft.
    Cents lowestBalance() const;
    Cents highestBalance() const;
    // The single biggest credit / debit in history(), by absolute amount
    // (the earliest one on a tie), or nullopt when there has been none.
    // Useful for flagging unusually large movements on a statement.
    std::optional<Transaction> largestCredit() const;
    std::optional<Transaction> largestDebit() const;

protected:
    // Lowest balance the account may reach. Overridden by account types
    // that allow overdrafts.
    virtual Cents minimumBalance() const { return 0; }
    void adjust(Cents delta, const std::string& memo) {
        balance_ += delta;
        history_.push_back({memo, delta, balance_});
    }

private:
    int id_;
    std::string owner_;
    Cents balance_ = 0;
    std::vector<Transaction> history_;
};

// May go negative down to -overdraftLimit.
class CheckingAccount : public Account {
public:
    CheckingAccount(int id, std::string owner, Cents overdraftLimit);
    std::string kind() const override { return "checking"; }
    Cents overdraftLimit() const { return overdraftLimit_; }
    // Changes the overdraft limit. Throws std::invalid_argument for a
    // negative limit and std::logic_error if the account is already
    // overdrawn by more than the new limit allows.
    void setOverdraftLimit(Cents limit);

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
    // Changes the annual rate for future interest payments; throws
    // std::invalid_argument outside 0..10000 bps (0% to 100%).
    void setAnnualRateBps(int annualRateBps);

    // Credits one month of interest (annual rate / 12), rounded half up to
    // the nearest cent, and returns the amount credited. Negative or zero
    // balances earn nothing.
    Cents applyMonthlyInterest();

private:
    int annualRateBps_;
};

}  // namespace bank
