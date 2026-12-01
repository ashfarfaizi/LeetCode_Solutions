#include "bank.hpp"

#include <stdexcept>

namespace bank {

int Bank::open(const std::string& owner) {
    int id = nextId_;
    accounts_.emplace(id, std::make_unique<Account>(id, owner));
    ++nextId_;
    return id;
}

Account* Bank::find(int id) {
    auto it = accounts_.find(id);
    return it == accounts_.end() ? nullptr : it->second.get();
}

const Account* Bank::find(int id) const {
    auto it = accounts_.find(id);
    return it == accounts_.end() ? nullptr : it->second.get();
}

Account& Bank::get(int id) {
    Account* a = find(id);
    if (!a) throw std::out_of_range("no such account: " + std::to_string(id));
    return *a;
}

std::vector<const Account*> Bank::accounts() const {
    std::vector<const Account*> out;
    out.reserve(accounts_.size());
    for (const auto& [id, acct] : accounts_) out.push_back(acct.get());
    return out;
}

Cents Bank::totalDeposits() const {
    Cents total = 0;
    for (const auto& [id, acct] : accounts_) total += acct->balance();
    return total;
}

}  // namespace bank
