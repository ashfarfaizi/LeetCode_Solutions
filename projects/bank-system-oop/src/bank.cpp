#include "bank.hpp"

#include <algorithm>
#include <cctype>
#include <stdexcept>

namespace bank {

int Bank::add(std::unique_ptr<Account> account) {
    int id = account->id();
    accounts_.emplace(id, std::move(account));
    ++nextId_;  // only advance once construction succeeded
    return id;
}

int Bank::open(const std::string& owner) {
    return add(std::make_unique<Account>(nextId_, owner));
}

int Bank::openChecking(const std::string& owner, Cents overdraftLimit) {
    return add(std::make_unique<CheckingAccount>(nextId_, owner, overdraftLimit));
}

int Bank::openSavings(const std::string& owner, int annualRateBps) {
    return add(std::make_unique<SavingsAccount>(nextId_, owner, annualRateBps));
}

Cents Bank::applyMonthlyInterest() {
    Cents paid = 0;
    for (auto& [id, acct] : accounts_)
        if (auto* s = dynamic_cast<SavingsAccount*>(acct.get())) paid += s->applyMonthlyInterest();
    return paid;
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

void Bank::transfer(int from, int to, Cents amount) {
    if (from == to) throw std::invalid_argument("cannot transfer to the same account");
    Account& src = get(from);
    Account& dst = get(to);
    if (amount <= 0) throw std::invalid_argument("transfer amount must be positive");
    // Validate before touching either balance: after this check withdraw()
    // cannot throw, and a positive deposit() never does.
    if (!src.canWithdraw(amount))
        throw InsufficientFunds("insufficient funds in account " + std::to_string(from));
    src.withdraw(amount, "transfer to " + std::to_string(to));
    dst.deposit(amount, "transfer from " + std::to_string(from));
}

void Bank::setOverdraftLimit(int id, Cents limit) {
    auto* checking = dynamic_cast<CheckingAccount*>(&get(id));
    if (!checking)
        throw std::invalid_argument("account " + std::to_string(id) + " is not a checking account");
    checking->setOverdraftLimit(limit);
}

void Bank::setInterestRate(int id, int annualRateBps) {
    auto* savings = dynamic_cast<SavingsAccount*>(&get(id));
    if (!savings)
        throw std::invalid_argument("account " + std::to_string(id) + " is not a savings account");
    savings->setAnnualRateBps(annualRateBps);
}

void Bank::close(int id) {
    const Account& a = get(id);
    if (a.balance() != 0)
        throw std::logic_error("account " + std::to_string(id) + " has a non-zero balance of " +
                               formatMoney(a.balance()));
    accounts_.erase(id);  // nextId_ is untouched, so the id is not reused
}

std::vector<int> Bank::closeEmpty(bool onlyUnused) {
    std::vector<int> closed;
    for (auto it = accounts_.begin(); it != accounts_.end();) {
        const Account& acct = *it->second;
        if (acct.balance() == 0 && (!onlyUnused || acct.history().empty())) {
            closed.push_back(it->first);
            it = accounts_.erase(it);  // map order gives ascending ids
        } else {
            ++it;
        }
    }
    return closed;
}

Cents Bank::consolidate(int from, int into) {
    if (from == into) throw std::invalid_argument("cannot consolidate an account into itself");
    const Cents bal = get(from).balance();
    get(into);  // unknown target: throw before moving any money
    // transfer() is all-or-nothing, and afterwards `from` is at exactly zero,
    // so close() cannot throw.
    if (bal > 0) transfer(from, into, bal);
    if (bal < 0) transfer(into, from, -bal);
    close(from);
    return bal;
}

std::vector<const Account*> Bank::accounts() const {
    std::vector<const Account*> out;
    out.reserve(accounts_.size());
    for (const auto& [id, acct] : accounts_) out.push_back(acct.get());
    return out;
}

std::vector<const Account*> Bank::findByOwner(const std::string& query) const {
    auto lower = [](std::string s) {
        std::transform(s.begin(), s.end(), s.begin(),
                       [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
        return s;
    };
    const std::string needle = lower(query);
    std::vector<const Account*> out;
    for (const auto& [id, acct] : accounts_)
        if (lower(acct->owner()).find(needle) != std::string::npos) out.push_back(acct.get());
    return out;
}

std::vector<const Account*> Bank::topByBalance(std::size_t n) const {
    std::vector<const Account*> all = accounts();  // already in id order
    n = std::min(n, all.size());
    std::partial_sort(all.begin(), all.begin() + n, all.end(),
                      [](const Account* a, const Account* b) {
                          if (a->balance() != b->balance()) return a->balance() > b->balance();
                          return a->id() < b->id();
                      });
    all.resize(n);
    return all;
}

std::vector<const Account*> Bank::overdrawn() const {
    std::vector<const Account*> out;
    for (const auto& [id, acct] : accounts_)
        if (acct->balance() < 0) out.push_back(acct.get());
    std::stable_sort(out.begin(), out.end(), [](const Account* a, const Account* b) {
        return a->balance() < b->balance();  // stable: equal debts stay in id order
    });
    return out;
}

std::map<std::string, KindSummary> Bank::summaryByKind() const {
    std::map<std::string, KindSummary> out;
    for (const auto& [id, acct] : accounts_) {
        KindSummary& k = out[acct->kind()];
        ++k.count;
        k.total += acct->balance();
        if (acct->balance() < 0) k.overdrawn += acct->balance();
    }
    return out;
}

Cents Bank::totalDeposits() const {
    Cents total = 0;
    for (const auto& [id, acct] : accounts_) total += acct->balance();
    return total;
}

}  // namespace bank
