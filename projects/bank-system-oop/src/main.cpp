// Interactive front end: reads one command per line from stdin.
#include "bank.hpp"
#include "csv.hpp"

#include <iomanip>
#include <iostream>
#include <sstream>
#include <string>

#include <unistd.h>

namespace {

void printEntry(const bank::Transaction& t) {
    std::string amt = (t.amount > 0 ? "+" : "") + bank::formatMoney(t.amount);
    std::cout << std::left << std::setw(20) << t.memo << std::right << std::setw(12)
              << amt << std::setw(12) << bank::formatMoney(t.balanceAfter) << "\n";
}

void printHelp() {
    std::cout << "commands:\n"
                 "  open NAME            open a basic account, prints its id\n"
                 "  open-checking LIMIT NAME   checking account, overdraft up to LIMIT\n"
                 "  open-savings RATE NAME     savings account, RATE = annual % (e.g. 4.5)\n"
                 "  set-limit ID LIMIT   change a checking account's overdraft limit\n"
                 "  set-rate ID RATE     change a savings account's annual % rate\n"
                 "  interest             pay one month of interest to savings accounts\n"
                 "  deposit ID AMOUNT [MEMO]   add money (e.g. 12.50)\n"
                 "  withdraw ID AMOUNT [MEMO]  take money out\n"
                 "  transfer FROM TO AMOUNT    move money between accounts\n"
                 "  rename ID NAME       change an account's owner name\n"
                 "  close ID             close an account (balance must be 0.00)\n"
                 "  balance ID           show one account\n"
                 "  available ID         how much can be withdrawn (incl. overdraft)\n"
                 "  statement ID [N]     show an account's history (last N entries)\n"
                 "  search ID TEXT       statement entries whose memo contains TEXT\n"
                 "  csv ID               print an account's history as CSV\n"
                 "  list                 show all accounts\n"
                 "  find TEXT            list accounts whose owner contains TEXT\n"
                 "  summary              account count and balances per account type\n"
                 "  top [N]              N largest balances (default 3)\n"
                 "  overdrawn            accounts below zero, deepest debt first\n"
                 "  help | quit\n";
}

}  // namespace

int main() {
    bank::Bank b;
    std::string line;
    const bool interactive = isatty(STDIN_FILENO);  // only prompt for humans
    while ((interactive && std::cout << "> " << std::flush), std::getline(std::cin, line)) {
        std::istringstream in(line);
        std::string cmd;
        if (!(in >> cmd)) continue;
        try {
            if (cmd == "quit" || cmd == "exit") {
                break;
            } else if (cmd == "help") {
                printHelp();
            } else if (cmd == "open") {
                std::string name;
                std::getline(in >> std::ws, name);
                std::cout << "opened account " << b.open(name) << "\n";
            } else if (cmd == "open-checking" || cmd == "open-savings") {
                std::string num, name;
                if (!(in >> num) || !std::getline(in >> std::ws, name))
                    throw std::invalid_argument("usage: " + cmd + " NUMBER NAME");
                // A rate like "4.5" parses as 450 "cents", i.e. 450 basis points.
                bank::Cents v = bank::parseMoney(num);
                int id = cmd == "open-checking" ? b.openChecking(name, v)
                                                : b.openSavings(name, static_cast<int>(v));
                std::cout << "opened account " << id << "\n";
            } else if (cmd == "set-limit") {
                int id;
                std::string limit;
                if (!(in >> id >> limit)) throw std::invalid_argument("usage: set-limit ID LIMIT");
                bank::Cents c = bank::parseMoney(limit);
                b.setOverdraftLimit(id, c);
                std::cout << "overdraft limit of account " << id << " is now " << bank::formatMoney(c) << "\n";
            } else if (cmd == "set-rate") {
                int id;
                std::string rate;
                if (!(in >> id >> rate)) throw std::invalid_argument("usage: set-rate ID RATE");
                // Same trick as open-savings: "4.5" parses as 450 basis points.
                bank::Cents bps = bank::parseMoney(rate);
                if (bps > 10000) throw std::invalid_argument("interest rate must be between 0% and 100%");
                b.setInterestRate(id, static_cast<int>(bps));
                std::cout << "interest rate of account " << id << " is now " << bank::formatMoney(bps) << "%\n";
            } else if (cmd == "interest") {
                std::cout << "paid " << bank::formatMoney(b.applyMonthlyInterest()) << " interest\n";
            } else if (cmd == "deposit" || cmd == "withdraw") {
                int id;
                std::string amount;
                if (!(in >> id >> amount))
                    throw std::invalid_argument("usage: " + cmd + " ID AMOUNT [MEMO]");
                bank::Cents c = bank::parseMoney(amount);
                std::string memo;
                std::getline(in >> std::ws, memo);  // optional free-text label
                if (memo.empty()) memo = cmd == "deposit" ? "deposit" : "withdrawal";
                if (cmd == "deposit") b.deposit(id, c, memo); else b.withdraw(id, c, memo);
                std::cout << "balance " << bank::formatMoney(b.get(id).balance()) << "\n";
            } else if (cmd == "transfer") {
                int from, to;
                std::string amount;
                if (!(in >> from >> to >> amount)) throw std::invalid_argument("usage: transfer FROM TO AMOUNT");
                b.transfer(from, to, bank::parseMoney(amount));
                std::cout << "ok: " << from << " -> " << to << "\n";
            } else if (cmd == "statement") {
                int id, n = -1;  // -1: whole history
                if (!(in >> id)) throw std::invalid_argument("usage: statement ID [N]");
                if (!(in >> std::ws).eof() && (!(in >> n) || n < 0))
                    throw std::invalid_argument("usage: statement ID [N], N >= 0");
                const bank::Account& acct = b.get(id);
                auto entries = n < 0 ? acct.history() : acct.recentHistory(static_cast<std::size_t>(n));
                for (const auto& t : entries) printEntry(t);
            } else if (cmd == "search") {
                int id;
                std::string text;
                if (!(in >> id) || !std::getline(in >> std::ws, text))
                    throw std::invalid_argument("usage: search ID TEXT");
                const auto hits = b.get(id).searchHistory(text);
                bank::Cents net = 0;
                for (const auto& t : hits) {
                    net += t.amount;
                    printEntry(t);
                }
                std::cout << hits.size() << (hits.size() == 1 ? " entry" : " entries")
                          << ", net " << (net > 0 ? "+" : "") << bank::formatMoney(net) << "\n";
            } else if (cmd == "rename") {
                int id;
                std::string name;
                if (!(in >> id) || !std::getline(in >> std::ws, name))
                    throw std::invalid_argument("usage: rename ID NAME");
                b.rename(id, name);
                std::cout << "renamed account " << id << " to " << name << "\n";
            } else if (cmd == "csv") {
                int id;
                if (!(in >> id)) throw std::invalid_argument("usage: csv ID");
                std::cout << bank::statementCsv(b.get(id));
            } else if (cmd == "close") {
                int id;
                if (!(in >> id)) throw std::invalid_argument("usage: close ID");
                b.close(id);
                std::cout << "closed account " << id << "\n";
            } else if (cmd == "balance") {
                int id;
                if (!(in >> id)) throw std::invalid_argument("usage: balance ID");
                const auto& a = b.get(id);
                std::cout << a.id() << " " << a.owner() << " " << bank::formatMoney(a.balance()) << "\n";
            } else if (cmd == "available") {
                int id;
                if (!(in >> id)) throw std::invalid_argument("usage: available ID");
                bank::Cents avail = b.get(id).available();  // may throw: print nothing first
                std::cout << "available " << bank::formatMoney(avail) << "\n";
            } else if (cmd == "list" || cmd == "find") {
                std::string query;
                if (cmd == "find" && !std::getline(in >> std::ws, query))
                    throw std::invalid_argument("usage: find TEXT");
                bank::Cents total = 0;
                for (const auto* a : b.findByOwner(query)) {
                    total += a->balance();
                    std::cout << a->id() << "\t" << a->kind() << "\t" << a->owner() << "\t"
                              << bank::formatMoney(a->balance()) << "\n";
                }
                std::cout << "total\t" << bank::formatMoney(total) << "\n";
            } else if (cmd == "summary") {
                std::size_t count = 0;
                for (const auto& [kind, k] : b.summaryByKind()) {
                    count += k.count;
                    std::cout << kind << "\t" << k.count << "\t" << bank::formatMoney(k.total);
                    if (k.overdrawn < 0) std::cout << "\t(overdrawn " << bank::formatMoney(-k.overdrawn) << ")";
                    std::cout << "\n";
                }
                std::cout << "all\t" << count << "\t" << bank::formatMoney(b.totalDeposits()) << "\n";
            } else if (cmd == "top") {
                int n = 3;
                if (!(in >> std::ws).eof() && (!(in >> n) || n <= 0))
                    throw std::invalid_argument("usage: top [N], N > 0");
                int rank = 0;
                for (const auto* a : b.topByBalance(static_cast<std::size_t>(n)))
                    std::cout << ++rank << ".\t" << a->id() << "\t" << a->owner() << "\t"
                              << bank::formatMoney(a->balance()) << "\n";
            } else if (cmd == "overdrawn") {
                bank::Cents debt = 0;
                const auto list = b.overdrawn();
                for (const auto* a : list) {
                    debt += a->balance();
                    std::cout << a->id() << "\t" << a->owner() << "\t"
                              << bank::formatMoney(a->balance()) << "\t"
                              << bank::formatMoney(a->available()) << " left\n";
                }
                if (list.empty()) std::cout << "no overdrawn accounts\n";
                else std::cout << "total\t" << bank::formatMoney(debt) << "\n";
            } else {
                std::cout << "unknown command '" << cmd << "' (try help)\n";
            }
        } catch (const std::exception& e) {
            std::cout << "error: " << e.what() << "\n";
        }
    }
    return 0;
}
