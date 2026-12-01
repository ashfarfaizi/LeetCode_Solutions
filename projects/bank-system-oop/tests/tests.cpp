// Minimal self-contained test runner for bank-system-oop.
#include "bank.hpp"

#include <iostream>
#include <stdexcept>

static int failures = 0;
static int checks = 0;

#define CHECK(cond)                                                          \
    do {                                                                     \
        ++checks;                                                            \
        if (!(cond)) {                                                       \
            ++failures;                                                      \
            std::cerr << __FILE__ << ":" << __LINE__ << ": FAILED: " #cond "\n"; \
        }                                                                    \
    } while (0)

#define CHECK_THROWS(expr, Ex)                                               \
    do {                                                                     \
        bool thrown_ = false;                                                \
        try { expr; } catch (const Ex&) { thrown_ = true; }                  \
        CHECK(thrown_ && #expr);                                             \
    } while (0)

static void testMoney() {
    using namespace bank;
    CHECK(parseMoney("12") == 1200);
    CHECK(parseMoney("12.3") == 1230);
    CHECK(parseMoney("12.34") == 1234);
    CHECK(parseMoney("0.05") == 5);
    CHECK(parseMoney("-7.5") == -750);
    CHECK_THROWS(parseMoney("12.345"), std::invalid_argument);
    CHECK_THROWS(parseMoney("abc"), std::invalid_argument);
    CHECK_THROWS(parseMoney("1."), std::invalid_argument);
    CHECK_THROWS(parseMoney(""), std::invalid_argument);
    CHECK_THROWS(parseMoney("99999999999999999999"), std::invalid_argument);
    CHECK(formatMoney(1234) == "12.34");
    CHECK(formatMoney(5) == "0.05");
    CHECK(formatMoney(-750) == "-7.50");
    CHECK(formatMoney(0) == "0.00");
}

static void testAccount() {
    bank::Account a(1, "Ada");
    CHECK(a.balance() == 0);
    a.deposit(500);
    a.withdraw(200);
    CHECK(a.balance() == 300);
    CHECK_THROWS(a.withdraw(301), bank::InsufficientFunds);
    CHECK(a.balance() == 300);  // failed withdrawal leaves balance untouched
    CHECK_THROWS(a.deposit(0), std::invalid_argument);
    CHECK_THROWS(a.withdraw(-5), std::invalid_argument);
    CHECK_THROWS(bank::Account(2, ""), std::invalid_argument);
    CHECK(a.kind() == "basic");
}

static void testBank() {
    bank::Bank b;
    int x = b.open("Ada");
    int y = b.open("Grace");
    CHECK(x == 1 && y == 2);
    b.deposit(x, 1000);
    b.deposit(y, 250);
    b.withdraw(x, 100);
    CHECK(b.get(x).balance() == 900);
    CHECK(b.totalDeposits() == 1150);
    CHECK(b.find(3) == nullptr);
    CHECK_THROWS(b.get(3), std::out_of_range);
    auto list = b.accounts();
    CHECK(list.size() == 2 && list[0]->owner() == "Ada" && list[1]->owner() == "Grace");
}

int main() {
    testMoney();
    testAccount();
    testBank();
    std::cout << checks - failures << "/" << checks << " checks passed\n";
    return failures == 0 ? 0 : 1;
}
