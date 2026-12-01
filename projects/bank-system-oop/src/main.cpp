// Interactive front end: reads one command per line from stdin.
#include "bank.hpp"

#include <iostream>
#include <sstream>
#include <string>

#include <unistd.h>

namespace {

void printHelp() {
    std::cout << "commands:\n"
                 "  open NAME            open a basic account, prints its id\n"
                 "  open-checking LIMIT NAME   checking account, overdraft up to LIMIT\n"
                 "  open-savings RATE NAME     savings account, RATE = annual % (e.g. 4.5)\n"
                 "  interest             pay one month of interest to savings accounts\n"
                 "  deposit ID AMOUNT    add money (e.g. 12.50)\n"
                 "  withdraw ID AMOUNT   take money out\n"
                 "  balance ID           show one account\n"
                 "  list                 show all accounts\n"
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
            } else if (cmd == "interest") {
                std::cout << "paid " << bank::formatMoney(b.applyMonthlyInterest()) << " interest\n";
            } else if (cmd == "deposit" || cmd == "withdraw") {
                int id;
                std::string amount;
                if (!(in >> id >> amount)) throw std::invalid_argument("usage: " + cmd + " ID AMOUNT");
                bank::Cents c = bank::parseMoney(amount);
                if (cmd == "deposit") b.deposit(id, c); else b.withdraw(id, c);
                std::cout << "balance " << bank::formatMoney(b.get(id).balance()) << "\n";
            } else if (cmd == "balance") {
                int id;
                if (!(in >> id)) throw std::invalid_argument("usage: balance ID");
                const auto& a = b.get(id);
                std::cout << a.id() << " " << a.owner() << " " << bank::formatMoney(a.balance()) << "\n";
            } else if (cmd == "list") {
                for (const auto* a : b.accounts())
                    std::cout << a->id() << "\t" << a->kind() << "\t" << a->owner() << "\t"
                              << bank::formatMoney(a->balance()) << "\n";
                std::cout << "total\t" << bank::formatMoney(b.totalDeposits()) << "\n";
            } else {
                std::cout << "unknown command '" << cmd << "' (try help)\n";
            }
        } catch (const std::exception& e) {
            std::cout << "error: " << e.what() << "\n";
        }
    }
    return 0;
}
