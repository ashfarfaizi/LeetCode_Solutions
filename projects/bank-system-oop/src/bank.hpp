#pragma once
// Owns all accounts and hands out sequential account ids.

#include "account.hpp"

#include <map>
#include <memory>
#include <string>
#include <vector>

namespace bank {

// Aggregate figures for one kind of account (see Bank::summaryByKind).
struct KindSummary {
    std::size_t count = 0;
    Cents total = 0;       // sum of balances, may be negative
    Cents overdrawn = 0;   // sum of negative balances only (<= 0)
};

class Bank {
public:
    // Opens a basic account and returns its id.
    int open(const std::string& owner);
    // Opens a checking account that may be overdrawn by up to `overdraftLimit`.
    int openChecking(const std::string& owner, Cents overdraftLimit);
    // Opens a savings account paying `annualRateBps` basis points per year.
    int openSavings(const std::string& owner, int annualRateBps);

    // Returns nullptr when no account has this id.
    Account* find(int id);
    const Account* find(int id) const;

    // Like find() but throws std::out_of_range for unknown ids.
    Account& get(int id);

    // `memo` labels the entry in the account's statement.
    void deposit(int id, Cents amount, const std::string& memo = "deposit") {
        get(id).deposit(amount, memo);
    }
    void withdraw(int id, Cents amount, const std::string& memo = "withdrawal") {
        get(id).withdraw(amount, memo);
    }

    // Renames the holder of account `id` (throws for unknown ids or an
    // empty name).
    void rename(int id, const std::string& owner) { get(id).setOwner(owner); }

    // Changes the overdraft limit of checking account `id`. Throws
    // std::invalid_argument if the account is not a checking account (see
    // CheckingAccount::setOverdraftLimit for the other errors).
    void setOverdraftLimit(int id, Cents limit);

    // Changes the annual interest rate (basis points) of savings account
    // `id`. Throws std::invalid_argument if the account is not a savings
    // account or the rate is out of range. Already-paid interest is kept.
    void setInterestRate(int id, int annualRateBps);

    // Moves money between two different accounts. Either both sides are
    // updated or (on any exception) neither is.
    void transfer(int from, int to, Cents amount);

    // Closes an account. Its balance must be exactly zero (withdraw or
    // transfer the money out first, or pay off an overdraft); throws
    // std::logic_error otherwise. Closed ids are never handed out again.
    void close(int id);

    // Folds account `from` into account `into` and closes `from`. A positive
    // balance is transferred into `into`; a negative one (an overdraft) is
    // paid off from `into`. Returns the signed amount `into` gained (negative
    // when it paid off a debt, 0 for an empty account). Throws
    // std::invalid_argument when both ids are the same, std::out_of_range for
    // unknown ids and InsufficientFunds if `into` cannot cover the debt; on
    // any exception neither account changes.
    Cents consolidate(int from, int into);

    // Closes every account whose balance is exactly zero and returns their
    // ids in ascending order. With `onlyUnused`, accounts that have any
    // history (money has moved through them, even if it all left again) are
    // kept, so only accounts that were opened and never used are removed.
    std::vector<int> closeEmpty(bool onlyUnused = false);

    // Accounts in id order.
    std::vector<const Account*> accounts() const;
    // Accounts (in id order) whose owner contains `query`, ignoring ASCII
    // case. An empty query matches every account.
    std::vector<const Account*> findByOwner(const std::string& query) const;
    // Up to `n` accounts with the highest balances, largest first; ties are
    // broken by id so the order is stable.
    std::vector<const Account*> topByBalance(std::size_t n) const;
    // Accounts with a negative balance, deepest debt first; ties are broken
    // by id. Useful for chasing overdrafts before month end.
    std::vector<const Account*> overdrawn() const;

    // Per-kind totals keyed by Account::kind(), in alphabetical order.
    // Kinds with no open accounts are omitted.
    std::map<std::string, KindSummary> summaryByKind() const;
    // Sum of all balances.
    Cents totalDeposits() const;

    // Pays one month of interest into every savings account; returns the
    // total amount paid.
    Cents applyMonthlyInterest();

private:
    int add(std::unique_ptr<Account> account);

    int nextId_ = 1;
    std::map<int, std::unique_ptr<Account>> accounts_;
};

}  // namespace bank
