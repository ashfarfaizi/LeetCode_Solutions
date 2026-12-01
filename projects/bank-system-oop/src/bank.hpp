#pragma once
// Owns all accounts and hands out sequential account ids.

#include "account.hpp"

#include <map>
#include <memory>
#include <string>
#include <vector>

namespace bank {

class Bank {
public:
    // Opens a basic account and returns its id.
    int open(const std::string& owner);

    // Returns nullptr when no account has this id.
    Account* find(int id);
    const Account* find(int id) const;

    // Like find() but throws std::out_of_range for unknown ids.
    Account& get(int id);

    void deposit(int id, Cents amount) { get(id).deposit(amount); }
    void withdraw(int id, Cents amount) { get(id).withdraw(amount); }

    // Accounts in id order.
    std::vector<const Account*> accounts() const;
    // Sum of all balances.
    Cents totalDeposits() const;

private:
    int nextId_ = 1;
    std::map<int, std::unique_ptr<Account>> accounts_;
};

}  // namespace bank
