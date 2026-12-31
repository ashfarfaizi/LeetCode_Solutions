// Minimal self-contained test runner for cli-todo.
#include "todo.hpp"

#include <cstdio>
#include <fstream>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>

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

static bool loadThrows(const std::string& text) {
    std::istringstream in(text);
    try {
        todo::TodoList::load(in);
    } catch (const std::runtime_error&) {
        return true;
    }
    return false;
}

static void testAddAndComplete() {
    todo::TodoList l;
    CHECK(l.add("buy milk") == 1);
    CHECK(l.add("call mum") == 2);
    CHECK(l.tasks().size() == 2);
    CHECK(l.complete(2));
    CHECK(!l.complete(7));
    CHECK(l.find(2)->done);
    CHECK(!l.find(1)->done);
    CHECK(!l.find(3).has_value());
}

static void testSanitizesNewlines() {
    todo::TodoList l;
    l.add("line one\nline two\r");
    CHECK(l.tasks()[0].text == "line one line two ");
}

static void testRoundTrip() {
    todo::TodoList l;
    l.add("first");
    l.add("tab\there");
    l.complete(1);
    std::stringstream ss;
    l.save(ss);
    todo::TodoList r = todo::TodoList::load(ss);
    CHECK(r.tasks().size() == 2);
    CHECK(r.tasks()[0].done && r.tasks()[0].text == "first");
    CHECK(!r.tasks()[1].done && r.tasks()[1].text == "tab\there");
    CHECK(r.nextId() == 3);
}

static void testIdsNotReusedAfterLoad() {
    std::istringstream in("# cli-todo v1\n5\t0\tlate\n");
    todo::TodoList l = todo::TodoList::load(in);
    CHECK(l.add("next") == 6);
}

static void testIdsNotReusedAfterRemoveAndReload() {
    todo::TodoList l;
    l.add("a");
    l.add("b");
    l.add("c");
    l.remove(3);
    l.complete(2);
    l.clearDone();
    std::stringstream buf;
    l.save(buf);
    todo::TodoList back = todo::TodoList::load(buf);
    CHECK(back.tasks().size() == 1);
    CHECK(back.nextId() == 4);
    CHECK(back.add("d") == 4);

    std::istringstream junk("# cli-todo v2\n# next-id oops\n2\t0\tN\tx\n");
    CHECK(todo::TodoList::load(junk).nextId() == 3);
}

static void testRejectsMalformed() {
    CHECK(loadThrows("1 0 no tabs\n"));
    CHECK(loadThrows("x\t0\tbad id\n"));
    CHECK(loadThrows("0\t0\tzero id\n"));
    CHECK(loadThrows("1\t2\tbad flag\n"));
    CHECK(loadThrows("1\t0\ta\n1\t0\tduplicate\n"));
    CHECK(!loadThrows("# comment\n\n1\t1\tok\n"));
}

static void testRemoveAndEdit() {
    todo::TodoList l;
    l.add("a");
    l.add("b");
    l.add("c");
    CHECK(l.remove(2));
    CHECK(!l.remove(2));
    CHECK(l.tasks().size() == 2);
    CHECK(l.tasks()[1].id == 3);
    CHECK(l.add("d") == 4);  // removed id 2 is not reused
    CHECK(l.edit(1, "alpha\nbeta"));
    CHECK(l.find(1)->text == "alpha beta");
    CHECK(!l.edit(2, "gone"));
}

static void testAppend() {
    todo::TodoList l;
    int id = l.add("buy milk");
    CHECK(l.append(id, "and eggs"));
    CHECK(l.find(id)->text == "buy milk and eggs");
    CHECK(l.append(id, "from\nthe shop"));  // newlines sanitized like add/edit
    CHECK(l.find(id)->text == "buy milk and eggs from the shop");
    CHECK(l.append(id, ""));                 // no-op, no trailing space
    CHECK(l.find(id)->text == "buy milk and eggs from the shop");
    CHECK(!l.append(99, "x"));
}

static void testPrepend() {
    todo::TodoList l;
    int id = l.add("call mum");
    CHECK(l.prepend(id, "URGENT:"));
    CHECK(l.find(id)->text == "URGENT: call mum");
    CHECK(l.prepend(id, ""));  // no-op, no leading space
    CHECK(l.find(id)->text == "URGENT: call mum");
    CHECK(l.prepend(id, "a\nb"));  // newlines sanitized like add/edit
    CHECK(l.find(id)->text == "a b URGENT: call mum");
    int empty = l.add("");
    CHECK(l.prepend(empty, "x"));
    CHECK(l.find(empty)->text == "x");
    CHECK(!l.prepend(99, "x"));
}

static void testSubstitute() {
    todo::TodoList l;
    int id = l.add("by milk and by bread");
    CHECK(l.substitute(id, "by", "buy") == 2);
    CHECK(l.find(id)->text == "buy milk and buy bread");
    CHECK(l.substitute(id, "eggs", "jam") == 0);   // not found: unchanged
    CHECK(l.find(id)->text == "buy milk and buy bread");
    CHECK(l.substitute(id, "", "x") == 0);         // empty needle is a no-op
    CHECK(l.substitute(id, " and buy bread", "") == 1);
    CHECK(l.find(id)->text == "buy milk");
    CHECK(l.substitute(id, "milk", "milk\noat") == 1);  // replacement sanitized
    CHECK(l.find(id)->text == "buy milk oat");
    int aa = l.add("aaa");
    CHECK(l.substitute(aa, "aa", "a") == 1);       // non-overlapping, left to right
    CHECK(l.find(aa)->text == "aa");
    CHECK(!l.substitute(99, "a", "b"));
}

static void testDuplicate() {
    todo::TodoList l;
    int a = l.add("water plants", todo::Priority::Low);
    l.complete(a);
    auto copy = l.duplicate(a);
    CHECK(copy && *copy == a + 1);
    CHECK(l.find(*copy)->text == "water plants");
    CHECK(l.find(*copy)->priority == todo::Priority::Low);
    CHECK(!l.find(*copy)->done);   // the copy starts pending
    CHECK(l.find(a)->done);        // the original is untouched
    CHECK(!l.duplicate(99));
    CHECK(l.tasks().size() == 2);  // failed duplicate adds nothing
}

static void testPriorities() {
    CHECK(todo::parsePriority("high") == todo::Priority::High);
    CHECK(todo::parsePriority("l") == todo::Priority::Low);
    CHECK(!todo::parsePriority("urgent").has_value());

    todo::TodoList l;
    l.add("normal a");
    l.add("low", todo::Priority::Low);
    l.add("high", todo::Priority::High);
    l.add("normal b");
    auto s = l.sorted();
    CHECK(s[0].id == 3 && s[1].id == 1 && s[2].id == 4 && s[3].id == 2);
    CHECK(l.tasks()[0].id == 1);  // storage order is untouched
    CHECK(l.setPriority(4, todo::Priority::High));
    CHECK(!l.setPriority(9, todo::Priority::High));
    CHECK(l.sorted()[1].id == 4);

    std::stringstream ss;
    l.save(ss);
    todo::TodoList r = todo::TodoList::load(ss);
    CHECK(r.find(2)->priority == todo::Priority::Low);
    CHECK(r.find(3)->priority == todo::Priority::High);
    CHECK(r.find(1)->priority == todo::Priority::Normal);
}

static void testLoadsV1Files() {
    std::istringstream in("# cli-todo v1\n1\t0\tH\tlooks like v2\n");
    todo::TodoList l = todo::TodoList::load(in);
    CHECK(l.find(1)->text == "H\tlooks like v2");
    CHECK(l.find(1)->priority == todo::Priority::Normal);
    CHECK(loadThrows("# cli-todo v2\n1\t0\tX\tbad level\n"));
    CHECK(loadThrows("# cli-todo v2\n1\t0\tno level\n"));
}

static void testClearDone() {
    todo::TodoList l;
    l.add("a");
    l.add("b");
    l.add("c");
    CHECK(l.clearDone() == 0);
    l.complete(1);
    l.complete(3);
    CHECK(l.clearDone() == 2);
    CHECK(l.tasks().size() == 1 && l.tasks()[0].id == 2);
    CHECK(l.add("d") == 4);
}

static void testReopen() {
    todo::TodoList l;
    l.add("a");
    l.complete(1);
    CHECK(l.reopen(1));
    CHECK(!l.find(1)->done);
    CHECK(l.reopen(1));  // already pending: still succeeds, stays pending
    CHECK(!l.find(1)->done);
    CHECK(!l.reopen(2));
}

static void testSearch() {
    todo::TodoList l;
    l.add("Buy milk");
    l.add("call mum");
    l.add("buy bread", todo::Priority::High);
    auto hits = l.search("BUY");
    CHECK(hits.size() == 2);
    CHECK(hits[0].id == 3 && hits[1].id == 1);  // display order
    CHECK(l.search("mum").size() == 1);
    CHECK(l.search("xyz").empty());
    CHECK(l.search("").size() == 3);
}

static void testSaveFileIsAtomic() {
    const std::string path = "build/atomic_test.txt";
    todo::TodoList l;
    l.add("one");
    l.saveFile(path);
    l.add("two");
    l.saveFile(path);
    todo::TodoList r = todo::TodoList::loadFile(path);
    CHECK(r.tasks().size() == 2);
    CHECK(!std::ifstream(path + ".tmp").good());  // temp file cleaned up
    std::remove(path.c_str());
}

static void testStats() {
    todo::TodoList l;
    CHECK(l.stats().total == 0);
    l.add("a", todo::Priority::High);
    l.add("b");
    l.add("c", todo::Priority::Low);
    l.add("d", todo::Priority::High);
    l.complete(4);
    todo::Stats s = l.stats();
    CHECK(s.total == 4 && s.done == 1 && s.pending == 3);
    CHECK(s.pendingByPriority[2] == 1);
    CHECK(s.pendingByPriority[1] == 1);
    CHECK(s.pendingByPriority[0] == 1);
}

static void testNextPending() {
    todo::TodoList l;
    CHECK(!l.nextPending());
    l.add("a");
    l.add("b", todo::Priority::Low);
    CHECK(l.nextPending()->id == 1);
    l.add("c", todo::Priority::High);
    l.add("d", todo::Priority::High);
    CHECK(l.nextPending()->id == 3);
    l.complete(3);
    CHECK(l.nextPending()->id == 4);
    l.complete(4);
    l.complete(1);
    CHECK(l.nextPending()->id == 2);
    l.complete(2);
    CHECK(!l.nextPending());
}

static void testToMarkdown() {
    todo::TodoList l;
    CHECK(todo::toMarkdown(l).empty());
    l.add("buy milk");
    l.add("pay rent", todo::Priority::High);
    l.add("fix *bold* [link]", todo::Priority::Low);
    l.complete(1);
    CHECK(todo::toMarkdown(l) ==
          "- [ ] **pay rent**\n"
          "- [x] buy milk\n"
          "- [ ] _fix \\*bold\\* \\[link\\]_\n");
}

static void testToCsv() {
    todo::TodoList l;
    CHECK(todo::toCsv(l) == "id,done,priority,text\r\n");
    l.add("buy milk");
    l.add("pay rent, today", todo::Priority::High);
    l.add("read \"SICP\"", todo::Priority::Low);
    l.complete(1);
    CHECK(todo::toCsv(l) ==
          "id,done,priority,text\r\n"
          "2,no,high,\"pay rent, today\"\r\n"
          "1,yes,normal,buy milk\r\n"
          "3,no,low,\"read \"\"SICP\"\"\"\r\n");
}

static void testToJson() {
    todo::TodoList empty;
    CHECK(todo::toJson(empty) == "[]\n");

    todo::TodoList l;
    l.add("say \"hi\" \\ bye");
    l.add("pay rent", todo::Priority::High);
    l.add("tab\there", todo::Priority::Low);
    l.complete(1);
    CHECK(todo::toJson(l) ==
          "[\n"
          "  {\"id\":2,\"done\":false,\"priority\":\"high\",\"text\":\"pay rent\"},\n"
          "  {\"id\":1,\"done\":true,\"priority\":\"normal\",\"text\":\"say \\\"hi\\\" \\\\ bye\"},\n"
          "  {\"id\":3,\"done\":false,\"priority\":\"low\",\"text\":\"tab\\u0009here\"}\n"
          "]\n");
}

static void testFormat() {
    todo::Task t{3, "write tests", false};
    CHECK(todo::format(t) == "[ ] 3  write tests");
    t.done = true;
    CHECK(todo::format(t) == "[x] 3  write tests");
    t.priority = todo::Priority::High;
    CHECK(todo::format(t) == "[x] 3  (high) write tests");
}

static void testCompleteAll() {
    todo::TodoList l;
    CHECK(l.completeAll() == 0);
    l.add("a");
    l.add("b", todo::Priority::High);
    l.add("c");
    l.complete(2);
    CHECK(l.completeAll() == 2);
    CHECK(l.stats().pending == 0 && l.stats().done == 3);
    CHECK(!l.nextPending());
    CHECK(l.completeAll() == 0);  // nothing left to change
}

static void testCompleteMatching() {
    todo::TodoList l;
    l.add("Pay rent");
    l.add("pay phone bill", todo::Priority::High);
    l.add("call mum");
    l.add("PAY taxes");
    l.complete(4);
    CHECK(l.completeMatching("pay") == 2);  // 4 was already done
    CHECK(l.find(1)->done && l.find(2)->done && l.find(4)->done);
    CHECK(!l.find(3)->done);
    CHECK(l.completeMatching("pay") == 0);
    CHECK(l.completeMatching("nothing here") == 0);
    CHECK(l.completeMatching("") == 0);     // never matches everything
    CHECK(!l.find(3)->done);
    CHECK(l.completeMatching("MUM") == 1);
    CHECK(l.stats().pending == 0);
}

static void testReopenMatching() {
    todo::TodoList l;
    l.add("Pay rent");
    l.add("pay phone bill");
    l.add("call mum");
    l.add("water plants");
    l.completeAll();
    l.reopen(2);
    CHECK(l.reopenMatching("") == 0);          // never matches everything
    CHECK(l.reopenMatching("PAY") == 1);       // 2 was already pending
    CHECK(!l.find(1)->done && !l.find(2)->done);
    CHECK(l.find(3)->done && l.find(4)->done);
    CHECK(l.reopenMatching("pay") == 0);
    CHECK(l.reopenMatching("zzz") == 0);
    CHECK(l.reopenMatching("plant") == 1);
    CHECK(l.stats().done == 1);
    CHECK(l.completeMatching("pay") == 2 && l.reopenMatching("pay") == 2);  // round trip
}

static void testSetPriorityMatching() {
    todo::TodoList l;
    l.add("Pay rent");
    l.add("call mum", todo::Priority::Low);
    l.add("PAY taxes", todo::Priority::High);
    l.complete(1);
    CHECK(l.setPriorityMatching("", todo::Priority::High) == 0);  // never matches everything
    CHECK(l.setPriorityMatching("pay", todo::Priority::High) == 1);  // 3 was already high
    CHECK(l.find(1)->priority == todo::Priority::High);  // done tasks change too
    CHECK(l.find(1)->done);
    CHECK(l.find(2)->priority == todo::Priority::Low);
    CHECK(l.setPriorityMatching("pay", todo::Priority::High) == 0);
    CHECK(l.setPriorityMatching("zzz", todo::Priority::Low) == 0);
    CHECK(l.setPriorityMatching("A", todo::Priority::Normal) == 3);
    CHECK(l.stats().pendingByPriority[static_cast<int>(todo::Priority::Normal)] == 2);
}

static void testRemoveMatching() {
    todo::TodoList l;
    l.add("Pay rent");
    l.add("call mum");
    l.add("PAY taxes");
    l.complete(3);
    CHECK(l.removeMatching("") == 0);   // never matches everything
    CHECK(l.removeMatching("pay") == 2); // done tasks go too
    CHECK(!l.find(1) && !l.find(3));
    CHECK(l.find(2));
    CHECK(l.removeMatching("pay") == 0);
    CHECK(l.add("pay again") == 4);      // ids are not reused
}

static void testReopenAll() {
    todo::TodoList l;
    CHECK(l.reopenAll() == 0);
    l.add("a");
    l.add("b");
    l.add("c");
    l.complete(1);
    l.complete(3);
    CHECK(l.reopenAll() == 2);
    CHECK(l.stats().pending == 3 && l.stats().done == 0);
    CHECK(l.nextPending() && l.nextPending()->id == 1);
    CHECK(l.reopenAll() == 0);  // nothing left to change
}

static void testImportMarkdown() {
    // Round trip: export --md, then import into an empty list.
    todo::TodoList src;
    src.add("buy milk");
    src.add("pay rent", todo::Priority::High);
    src.add("fix *bold* [link] a_b\\", todo::Priority::Low);
    src.complete(1);
    std::istringstream md(todo::toMarkdown(src));
    todo::TodoList dst;
    CHECK(todo::importMarkdown(dst, md) == 3);
    CHECK(todo::toMarkdown(dst) == todo::toMarkdown(src));
    auto high = dst.search("rent");
    CHECK(high.size() == 1 && high[0].priority == todo::Priority::High && !high[0].done);
    auto low = dst.search("bold");
    CHECK(low.size() == 1 && low[0].text == "fix *bold* [link] a_b\\" &&
          low[0].priority == todo::Priority::Low);
    auto milk = dst.search("milk");
    CHECK(milk.size() == 1 && milk[0].done && milk[0].priority == todo::Priority::Normal);

    // Hand-written lists: other bullets, upper-case X, CRLF, indentation,
    // prose and malformed items are handled or skipped.
    std::istringstream hand(
        "# Groceries\r\n"
        "Some notes.\r\n"
        "  * [X] eggs\r\n"
        "- [ ] *bread*\r\n"
        "- [?] not a task\n"
        "- [ ]    \n"
        "-[ ] no space\n"
        "- [ ] ends with escaped \\_\n");
    todo::TodoList h;
    CHECK(todo::importMarkdown(h, hand) == 3);
    const auto& ts = h.tasks();
    CHECK(ts.size() == 3);
    CHECK(ts[0].text == "eggs" && ts[0].done);
    CHECK(ts[1].text == "bread" && ts[1].priority == todo::Priority::Low);
    CHECK(ts[2].text == "ends with escaped _" && ts[2].priority == todo::Priority::Normal);
}

int main() {
    testAddAndComplete();
    testSanitizesNewlines();
    testRoundTrip();
    testIdsNotReusedAfterLoad();
    testIdsNotReusedAfterRemoveAndReload();
    testRejectsMalformed();
    testRemoveAndEdit();
    testAppend();
    testPrepend();
    testSubstitute();
    testDuplicate();
    testPriorities();
    testLoadsV1Files();
    testClearDone();
    testCompleteAll();
    testCompleteMatching();
    testReopenMatching();
    testSetPriorityMatching();
    testRemoveMatching();
    testReopenAll();
    testReopen();
    testSearch();
    testSaveFileIsAtomic();
    testStats();
    testNextPending();
    testToMarkdown();
    testImportMarkdown();
    testToCsv();
    testToJson();
    testFormat();
    std::cout << checks - failures << "/" << checks << " checks passed\n";
    return failures == 0 ? 0 : 1;
}
