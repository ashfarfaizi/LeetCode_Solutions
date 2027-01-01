// Minimal self-contained test runner for bank-system-oop.
#include "bank.hpp"
#include "csv.hpp"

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

static void testChecking() {
    bank::CheckingAccount c(1, "Ada", 5000);
    c.deposit(1000);
    c.withdraw(4000);
    CHECK(c.balance() == -3000);
    c.withdraw(2000);
    CHECK(c.balance() == -5000);  // exactly at the -50.00 limit
    CHECK_THROWS(c.withdraw(1), bank::InsufficientFunds);
    CHECK(c.kind() == "checking");
    CHECK_THROWS(bank::CheckingAccount(2, "Bob", -1), std::invalid_argument);
}

static void testSavings() {
    bank::SavingsAccount s(1, "Ada", 600);  // 6% a year -> 0.5% a month
    s.deposit(100000);
    CHECK(s.applyMonthlyInterest() == 500);
    CHECK(s.balance() == 100500);
    CHECK_THROWS(s.withdraw(100501), bank::InsufficientFunds);  // no overdraft

    bank::SavingsAccount r(2, "Bob", 500);  // rounding: 1234 * 500 / 120000 = 5.14 -> 5
    r.deposit(1234);
    CHECK(r.applyMonthlyInterest() == 5);
    bank::SavingsAccount h(3, "Cy", 1200);  // 150 * 1% = 1.5 -> rounds up to 2
    h.deposit(150);
    CHECK(h.applyMonthlyInterest() == 2);
    bank::SavingsAccount z(4, "Di", 500);
    CHECK(z.applyMonthlyInterest() == 0);
    CHECK_THROWS(bank::SavingsAccount(5, "Ed", 10001), std::invalid_argument);
}

static void testBankAccountTypes() {
    bank::Bank b;
    int basic = b.open("Ada");
    int chk = b.openChecking("Bob", 2000);
    int sav = b.openSavings("Cy", 1200);
    CHECK(b.get(chk).kind() == "checking" && b.get(sav).kind() == "savings");
    b.deposit(basic, 1000);
    b.deposit(sav, 10000);
    b.withdraw(chk, 1500);  // overdraft
    CHECK(b.get(chk).balance() == -1500);
    CHECK(b.applyMonthlyInterest() == 100);
    CHECK(b.get(sav).balance() == 10100);
    CHECK(b.get(basic).balance() == 1000);  // basic accounts earn nothing
    // A failed open must not consume an id.
    CHECK_THROWS(b.openSavings("Bad", -1), std::invalid_argument);
    CHECK(b.open("Di") == 4);
}

static void testTransfer() {
    bank::Bank b;
    int a = b.open("Ada");
    int c = b.openChecking("Bob", 1000);
    b.deposit(a, 5000);
    b.transfer(a, c, 2000);
    CHECK(b.get(a).balance() == 3000 && b.get(c).balance() == 2000);
    b.transfer(c, a, 2500);  // dips into Bob's overdraft
    CHECK(b.get(c).balance() == -500 && b.get(a).balance() == 5500);

    // Failures leave both sides untouched.
    CHECK_THROWS(b.transfer(c, a, 501), bank::InsufficientFunds);
    CHECK_THROWS(b.transfer(a, 99, 100), std::out_of_range);
    CHECK_THROWS(b.transfer(a, a, 100), std::invalid_argument);
    CHECK_THROWS(b.transfer(a, c, 0), std::invalid_argument);
    CHECK(b.get(c).balance() == -500 && b.get(a).balance() == 5500);
    CHECK(b.totalDeposits() == 5000);  // transfers conserve money
}

static void testHistory() {
    bank::Bank b;
    int a = b.open("Ada");
    int s = b.openSavings("Cy", 1200);
    b.deposit(a, 1000);
    CHECK_THROWS(b.withdraw(a, 5000), bank::InsufficientFunds);  // not recorded
    b.transfer(a, s, 400);
    b.applyMonthlyInterest();
    const auto& ha = b.get(a).history();
    CHECK(ha.size() == 2);
    CHECK(ha[0].memo == "deposit" && ha[0].amount == 1000 && ha[0].balanceAfter == 1000);
    CHECK(ha[1].memo == "transfer to 2" && ha[1].amount == -400 && ha[1].balanceAfter == 600);
    const auto& hs = b.get(s).history();
    CHECK(hs.size() == 2);
    CHECK(hs[0].memo == "transfer from 1" && hs[0].amount == 400);
    CHECK(hs[1].memo == "interest" && hs[1].amount == 4 && hs[1].balanceAfter == 404);

    // Custom memos label statement entries.
    b.deposit(a, 250, "salary");
    b.withdraw(a, 100, "rent");
    CHECK(ha.size() == 4);
    CHECK(ha[2].memo == "salary" && ha[2].amount == 250 && ha[2].balanceAfter == 850);
    CHECK(ha[3].memo == "rent" && ha[3].amount == -100 && ha[3].balanceAfter == 750);
}

static void testClose() {
    bank::Bank b;
    int a = b.open("Ada");
    int c = b.openChecking("Bo", 5000);
    b.deposit(a, 300);
    CHECK_THROWS(b.close(a), std::logic_error);   // money still in it
    CHECK(b.find(a) != nullptr);
    b.withdraw(c, 200);                           // overdrawn: also not closable
    CHECK_THROWS(b.close(c), std::logic_error);
    b.transfer(a, c, 200);
    b.withdraw(a, 100);
    b.close(a);
    b.close(c);
    CHECK(b.find(a) == nullptr && b.find(c) == nullptr);
    CHECK(b.accounts().empty());
    CHECK_THROWS(b.close(a), std::out_of_range);  // already gone
    CHECK(b.open("Cy") == 3);                     // ids are not reused
}

static void testFindByOwner() {
    bank::Bank b;
    b.open("Ada Lovelace");
    b.open("Alan Turing");
    b.open("Grace Hopper");
    auto hits = b.findByOwner("la");
    CHECK(hits.size() == 2);
    CHECK(hits.size() == 2 && hits[0]->id() == 1 && hits[1]->id() == 2);  // id order
    CHECK(b.findByOwner("HOPPER").size() == 1);                         // case-insensitive
    CHECK(b.findByOwner("nobody").empty());
    CHECK(b.findByOwner("").size() == 3);
}

static void testTopByBalance() {
    bank::Bank b;
    int a = b.open("Ada");
    int c = b.openChecking("Bo", 5000);
    int d = b.open("Cy");
    int e = b.open("Di");
    b.deposit(a, 300);
    b.withdraw(c, 100);   // overdrawn ranks last
    b.deposit(d, 900);
    b.deposit(e, 300);    // ties Ada; lower id first
    auto top = b.topByBalance(3);
    CHECK(top.size() == 3);
    CHECK(top.size() == 3 && top[0]->id() == d && top[1]->id() == a && top[2]->id() == e);
    auto all = b.topByBalance(10);  // n larger than the bank
    CHECK(all.size() == 4 && all.back()->id() == c);
    CHECK(b.topByBalance(0).empty());
    CHECK(bank::Bank().topByBalance(3).empty());
}

static void testOverdrawn() {
    bank::Bank b;
    CHECK(b.overdrawn().empty());
    int a = b.openChecking("Ada", 50000);
    int c = b.openChecking("Cy", 50000);
    int d = b.open("Di");
    int e = b.openChecking("Ed", 50000);
    b.withdraw(a, 1000);
    b.withdraw(c, 25000);
    b.deposit(d, 9900);
    b.withdraw(e, 1000);          // same debt as Ada: id order
    auto list = b.overdrawn();
    CHECK(list.size() == 3);
    CHECK(list.size() == 3 && list[0]->id() == c && list[1]->id() == a && list[2]->id() == e);
    b.deposit(c, 25000);          // back to exactly zero: no longer overdrawn
    list = b.overdrawn();
    CHECK(list.size() == 2 && list[0]->id() == a);
}

static void testRename() {
    bank::Bank b;
    int a = b.open("Ada Byron");
    b.deposit(a, 1000);
    b.rename(a, "Ada Lovelace");
    CHECK(b.get(a).owner() == "Ada Lovelace");
    CHECK(b.get(a).balance() == 1000);           // balance untouched
    CHECK(b.get(a).history().size() == 1);       // no statement entry
    CHECK(b.findByOwner("lovelace").size() == 1);
    CHECK(b.findByOwner("byron").empty());
    CHECK_THROWS(b.rename(a, ""), std::invalid_argument);
    CHECK(b.get(a).owner() == "Ada Lovelace");   // failed rename keeps old name
    CHECK_THROWS(b.rename(99, "Nobody"), std::out_of_range);
}

static void testSetOverdraftLimit() {
    bank::Bank b;
    int c = b.openChecking("Bo", 5000);
    int plain = b.open("Ada");
    b.withdraw(c, 3000);                                   // balance -30.00
    b.setOverdraftLimit(c, 10000);
    b.withdraw(c, 6000);                                   // now allowed: -90.00
    CHECK(b.get(c).balance() == -9000);
    CHECK_THROWS(b.setOverdraftLimit(c, 8999), std::logic_error);  // below current debt
    CHECK_THROWS(b.setOverdraftLimit(c, -1), std::invalid_argument);
    b.setOverdraftLimit(c, 9000);                          // exactly the debt is fine
    CHECK(!b.get(c).canWithdraw(1));
    b.deposit(c, 9000);
    b.setOverdraftLimit(c, 0);                             // behaves like a basic account
    CHECK_THROWS(b.withdraw(c, 1), bank::InsufficientFunds);
    CHECK_THROWS(b.setOverdraftLimit(plain, 100), std::invalid_argument);
    CHECK_THROWS(b.setOverdraftLimit(42, 100), std::out_of_range);
}

static void testSetInterestRate() {
    bank::Bank b;
    int s = b.openSavings("Cy", 1200);                    // 12% a year = 1% a month
    int plain = b.open("Ada");
    b.deposit(s, 100000);
    CHECK(b.applyMonthlyInterest() == 1000);
    b.setInterestRate(s, 600);                            // 0.5% a month
    CHECK(b.applyMonthlyInterest() == 505);               // 1010.00 * 0.5%
    CHECK(b.get(s).balance() == 101505);
    b.setInterestRate(s, 0);
    CHECK(b.applyMonthlyInterest() == 0);
    CHECK_THROWS(b.setInterestRate(s, -1), std::invalid_argument);
    CHECK_THROWS(b.setInterestRate(s, 10001), std::invalid_argument);
    CHECK(static_cast<const bank::SavingsAccount&>(b.get(s)).annualRateBps() == 0);
    CHECK_THROWS(b.setInterestRate(plain, 100), std::invalid_argument);
    CHECK_THROWS(b.setInterestRate(42, 100), std::out_of_range);
}

static void testAvailable() {
    bank::Bank b;
    int plain = b.open("Ada");
    int c = b.openChecking("Bo", 5000);
    CHECK(b.get(plain).available() == 0);
    CHECK(b.get(c).available() == 5000);                 // overdraft only
    b.deposit(plain, 1234);
    CHECK(b.get(plain).available() == 1234);
    b.withdraw(c, 2000);                                  // -20.00
    CHECK(b.get(c).available() == 3000);
    CHECK(b.get(c).canWithdraw(3000) && !b.get(c).canWithdraw(3001));
    b.withdraw(c, b.get(c).available());                  // draw down to the limit
    CHECK(b.get(c).balance() == -5000 && b.get(c).available() == 0);
    CHECK(!b.get(c).canWithdraw(0));
}

static void testRecentHistory() {
    bank::Account a(1, "Ada");
    CHECK(a.recentHistory(3).empty());
    a.deposit(100, "one");
    a.deposit(200, "two");
    a.withdraw(50, "three");
    auto last2 = a.recentHistory(2);
    CHECK(last2.size() == 2 && last2[0].memo == "two" && last2[1].memo == "three");
    CHECK(last2.size() == 2 && last2[1].balanceAfter == 250);
    CHECK(a.recentHistory(10).size() == 3);   // fewer entries than asked for
    CHECK(a.recentHistory(0).empty());
}

static void testSearchHistory() {
    bank::Account a(1, "Ada");
    CHECK(a.searchHistory("coffee").empty());
    a.deposit(5000, "Salary");
    a.withdraw(250, "Coffee at Joe's");
    a.withdraw(1200, "groceries");
    a.withdraw(300, "coffee beans");
    auto hits = a.searchHistory("COFFEE");
    CHECK(hits.size() == 2);
    CHECK(hits.size() == 2 && hits[0].memo == "Coffee at Joe's" && hits[1].memo == "coffee beans");
    CHECK(hits.size() == 2 && hits[1].amount == -300 && hits[1].balanceAfter == 3250);
    CHECK(a.searchHistory("").size() == 4);
    CHECK(a.searchHistory("rent").empty());

    bank::Bank b;
    int x = b.open("Bo"), y = b.open("Cy");
    b.deposit(x, 1000);
    b.transfer(x, y, 400);
    CHECK(b.get(x).searchHistory("transfer").size() == 1);
    CHECK(b.get(y).searchHistory("from " + std::to_string(x)).size() == 1);
}

static void testTotals() {
    bank::Account a(1, "Ada");
    CHECK(a.totalIn() == 0 && a.totalOut() == 0);
    a.deposit(5000);
    a.withdraw(1250);
    a.deposit(300, "refund");
    a.withdraw(50);
    CHECK(a.totalIn() == 5300);
    CHECK(a.totalOut() == 1300);
    CHECK(a.balance() == a.totalIn() - a.totalOut());

    // Overdrawn checking accounts keep the identity, and transfers count on
    // both sides.
    bank::Bank b;
    int x = b.openChecking("Bo", 10000), y = b.open("Cy");
    b.deposit(x, 1000);
    b.transfer(x, y, 4000);
    CHECK(b.get(x).totalIn() == 1000 && b.get(x).totalOut() == 4000);
    CHECK(b.get(x).balance() == b.get(x).totalIn() - b.get(x).totalOut());
    CHECK(b.get(y).totalIn() == 4000 && b.get(y).totalOut() == 0);
}

static void testBalanceExtremes() {
    bank::Account a(1, "Ada");
    CHECK(a.lowestBalance() == 0 && a.highestBalance() == 0);
    a.deposit(5000);
    a.withdraw(4500);
    a.deposit(1000);
    CHECK(a.highestBalance() == 5000);
    CHECK(a.lowestBalance() == 0);  // opening balance counts
    CHECK(a.balance() == 1500);

    // A checking account that dips into its overdraft and recovers.
    bank::CheckingAccount c(2, "Bo", 10000);
    c.deposit(2000);
    c.withdraw(7000);
    c.deposit(9000);
    CHECK(c.lowestBalance() == -5000);
    CHECK(c.highestBalance() == 4000);
    CHECK(c.lowestBalance() <= c.balance() && c.balance() <= c.highestBalance());
}

static void testLargestMovements() {
    bank::Account a(1, "Ada");
    CHECK(!a.largestCredit() && !a.largestDebit());
    a.deposit(3000, "salary");
    a.deposit(500, "refund");
    CHECK(a.largestCredit()->memo == "salary");
    CHECK(!a.largestDebit());
    a.withdraw(1200, "rent");
    a.withdraw(300, "coffee");
    a.deposit(3000, "bonus");             // ties with salary: earliest wins
    a.withdraw(1200, "rent again");
    auto in = a.largestCredit(), out = a.largestDebit();
    CHECK(in && in->memo == "salary" && in->amount == 3000);
    CHECK(out && out->memo == "rent" && out->amount == -1200);
    CHECK(out->balanceAfter == 2300);

    bank::Bank b;
    int x = b.openChecking("Bo", 0), y = b.openChecking("Cy", 0);
    b.deposit(x, 10000);
    b.transfer(x, y, 7500);
    CHECK(b.get(x).largestDebit()->amount == -7500);
    CHECK(b.get(y).largestCredit()->amount == 7500);
}

static void testCsv() {
    using bank::csvField;
    CHECK(csvField("plain") == "plain");
    CHECK(csvField("") == "");
    CHECK(csvField("a,b") == "\"a,b\"");
    CHECK(csvField("say \"hi\"") == "\"say \"\"hi\"\"\"");
    CHECK(csvField("two\nlines") == "\"two\nlines\"");

    bank::Account a(1, "Ada");
    CHECK(bank::statementCsv(a) == "memo,amount,balance\n");
    a.deposit(1050, "salary, March");
    a.withdraw(5, "coffee");
    CHECK(bank::statementCsv(a) ==
          "memo,amount,balance\n"
          "\"salary, March\",10.50,10.50\n"
          "coffee,-0.05,10.45\n");
}

static void testSummaryByKind() {
    bank::Bank b;
    CHECK(b.summaryByKind().empty());
    int a = b.open("Ada");
    int c1 = b.openChecking("Bo", 10000);
    int c2 = b.openChecking("Cy", 10000);
    b.openSavings("Di", 400);
    b.deposit(a, 2500);
    b.withdraw(c1, 4000);
    b.deposit(c2, 1000);
    auto s = b.summaryByKind();
    CHECK(s.size() == 3);
    CHECK(s["basic"].count == 1 && s["basic"].total == 2500 && s["basic"].overdrawn == 0);
    CHECK(s["checking"].count == 2 && s["checking"].total == -3000);
    CHECK(s["checking"].overdrawn == -4000);
    CHECK(s["savings"].count == 1 && s["savings"].total == 0);
    CHECK(s.begin()->first == "basic");   // alphabetical order
    b.close(b.findByOwner("Di").front()->id());
    CHECK(b.summaryByKind().count("savings") == 0);
}

static void testConsolidate() {
    bank::Bank b;
    int a = b.open("Ada"), s = b.openSavings("Ada", 300), c = b.openChecking("Ada", 5000);
    b.deposit(a, 2500);
    CHECK(b.consolidate(a, s) == 2500);
    CHECK(!b.find(a) && b.get(s).balance() == 2500);
    CHECK(b.get(s).history().back().memo == "transfer from " + std::to_string(a));

    b.withdraw(c, 1500);                                 // overdrawn by 15.00
    CHECK(b.consolidate(c, s) == -1500);                 // savings pays the debt
    CHECK(!b.find(c) && b.get(s).balance() == 1000);

    int e = b.open("Ada");                               // empty account: just closed
    CHECK(b.consolidate(e, s) == 0 && !b.find(e));
    CHECK(b.get(s).balance() == 1000);

    // Failures leave both accounts untouched.
    int d = b.openChecking("Bo", 5000), poor = b.open("Bo");
    b.withdraw(d, 4000);
    CHECK_THROWS(b.consolidate(d, poor), bank::InsufficientFunds);
    CHECK(b.get(d).balance() == -4000 && b.get(poor).balance() == 0);
    CHECK_THROWS(b.consolidate(d, d), std::invalid_argument);
    CHECK_THROWS(b.consolidate(d, 999), std::out_of_range);
    CHECK_THROWS(b.consolidate(999, d), std::out_of_range);
    CHECK(b.find(d) && b.get(d).balance() == -4000);
}

static void testCloseEmpty() {
    bank::Bank b;
    int fresh = b.open("Ada"), used = b.open("Bo"), rich = b.openSavings("Cy", 200);
    int debt = b.openChecking("Di", 5000), fresh2 = b.openChecking("Ed", 1000);
    b.deposit(used, 1000);
    b.withdraw(used, 1000);                              // back to zero, but has history
    b.deposit(rich, 700);
    b.withdraw(debt, 300);

    CHECK((b.closeEmpty(true) == std::vector<int>{fresh, fresh2}));
    CHECK(!b.find(fresh) && !b.find(fresh2) && b.find(used));
    CHECK((b.closeEmpty() == std::vector<int>{used}));
    CHECK(!b.find(used));
    CHECK(b.find(rich) && b.find(debt));                 // non-zero balances stay open
    CHECK(b.closeEmpty().empty());                       // nothing left to close
    CHECK(b.accounts().size() == 2 && b.totalDeposits() == 400);
    int next = b.open("Fay");
    CHECK(next == fresh2 + 1);                           // closed ids are not reused
}

int main() {
    testMoney();
    testAccount();
    testBank();
    testChecking();
    testSavings();
    testBankAccountTypes();
    testTransfer();
    testHistory();
    testClose();
    testFindByOwner();
    testTopByBalance();
    testOverdrawn();
    testRename();
    testSetOverdraftLimit();
    testSetInterestRate();
    testAvailable();
    testRecentHistory();
    testSearchHistory();
    testTotals();
    testBalanceExtremes();
    testLargestMovements();
    testCsv();
    testSummaryByKind();
    testConsolidate();
    testCloseEmpty();
    std::cout << checks - failures << "/" << checks << " checks passed\n";
    return failures == 0 ? 0 : 1;
}
