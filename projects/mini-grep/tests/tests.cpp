// Minimal self-contained test runner for mini-grep.
#include "grep.hpp"

#include <iostream>
#include <sstream>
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

static mgrep::Matcher make(const std::string& pattern, bool ignoreCase = false) {
    mgrep::Options o;
    o.pattern = pattern;
    o.ignoreCase = ignoreCase;
    return mgrep::Matcher(o);
}

static void testLiteralMatch() {
    auto m = make("err");
    CHECK(m.matches("error: disk full"));
    CHECK(m.matches("an err here"));
    CHECK(!m.matches("ERROR"));
    CHECK(!m.matches(""));
    CHECK(make("").matches("anything"));  // empty pattern matches every line
}

static void testIgnoreCase() {
    auto m = make("ErR", true);
    CHECK(m.matches("ERROR"));
    CHECK(m.matches("error"));
    CHECK(!m.matches("e r r"));
}

static void testScan() {
    std::istringstream in("alpha\nbeta\ngamma\nalphabet\n");
    std::ostringstream out;
    CHECK(mgrep::scan(in, out, make("alpha")) == 2);
    CHECK(out.str() == "alpha\nalphabet\n");
}

static void testScanWithLabel() {
    std::istringstream in("one\ntwo\nthree");  // last line has no newline
    std::ostringstream out;
    CHECK(mgrep::scan(in, out, make("t"), "f.txt") == 2);
    CHECK(out.str() == "f.txt:two\nf.txt:three\n");
}

static void testLineNumbers() {
    mgrep::Options o;
    o.pattern = "a";
    o.lineNumbers = true;
    std::istringstream in("a1\nb2\na3\n");
    std::ostringstream out;
    CHECK(mgrep::scan(in, out, mgrep::Matcher(o), "x") == 2);
    CHECK(out.str() == "x:1:a1\nx:3:a3\n");
}

static void testCountOnly() {
    mgrep::Options o;
    o.pattern = "a";
    o.countOnly = true;
    o.lineNumbers = true;  // ignored when counting
    std::istringstream in("a\nb\na\na\n");
    std::ostringstream out;
    CHECK(mgrep::scan(in, out, mgrep::Matcher(o)) == 3);
    CHECK(out.str() == "3\n");

    std::istringstream none("b\n");
    std::ostringstream out2;
    CHECK(mgrep::scan(none, out2, mgrep::Matcher(o), "f") == 0);
    CHECK(out2.str() == "f:0\n");
}

static void testInvert() {
    mgrep::Options o;
    o.pattern = "#";
    o.invert = true;
    mgrep::Matcher m(o);
    CHECK(m.matches("key = value"));
    CHECK(!m.matches("# comment"));
    std::istringstream in("# a\nx\n# b\ny\n");
    std::ostringstream out;
    CHECK(mgrep::scan(in, out, m) == 2);
    CHECK(out.str() == "x\ny\n");
}

static void testWholeWord() {
    mgrep::Options o;
    o.pattern = "cat";
    o.wholeWord = true;
    mgrep::Matcher m(o);
    CHECK(m.matches("cat"));
    CHECK(m.matches("the cat sat"));
    CHECK(m.matches("(cat)"));
    CHECK(!m.matches("concatenate"));
    CHECK(!m.matches("cats"));
    CHECK(!m.matches("cat_food"));
    CHECK(m.matches("cats and a cat"));  // a later occurrence qualifies

    o.ignoreCase = true;
    CHECK(mgrep::Matcher(o).matches("Cat!"));
    o.invert = true;
    CHECK(mgrep::Matcher(o).matches("bobcat"));
}

static void testWholeLine() {
    mgrep::Options o;
    o.pattern = "done";
    o.wholeLine = true;
    CHECK(mgrep::Matcher(o).matches("done"));
    CHECK(!mgrep::Matcher(o).matches("done "));
    CHECK(!mgrep::Matcher(o).matches("undone"));
    o.ignoreCase = true;
    CHECK(mgrep::Matcher(o).matches("DONE"));
    o.wholeWord = true;  // -x takes precedence over -w
    CHECK(!mgrep::Matcher(o).matches("all done"));
    o.pattern = "";
    CHECK(mgrep::Matcher(o).matches(""));
    CHECK(!mgrep::Matcher(o).matches("x"));
}

static void testMaxCount() {
    mgrep::Options o;
    o.pattern = "a";
    o.maxCount = 2;
    std::istringstream in("a1\nb\na2\na3\na4\n");
    std::ostringstream out;
    CHECK(mgrep::scan(in, out, mgrep::Matcher(o)) == 2);
    CHECK(out.str() == "a1\na2\n");
    std::string rest;
    std::getline(in, rest);
    CHECK(rest == "a3");  // stopped right after the second match

    o.countOnly = true;
    std::istringstream in2("a\na\na\n");
    std::ostringstream out2;
    CHECK(mgrep::scan(in2, out2, mgrep::Matcher(o)) == 2);
    CHECK(out2.str() == "2\n");

    o.countOnly = false;
    o.maxCount = 0;  // no limit
    std::istringstream in3("a\na\na\n");
    std::ostringstream out3;
    CHECK(mgrep::scan(in3, out3, mgrep::Matcher(o)) == 3);
}

static void testAnyMatch() {
    std::istringstream in("x\nneedle\nmore\n");
    CHECK(mgrep::anyMatch(in, make("needle")));
    std::string rest;
    std::getline(in, rest);
    CHECK(rest == "more");  // stops at the first selected line

    std::istringstream none("x\ny\n");
    CHECK(!mgrep::anyMatch(none, make("needle")));
    std::istringstream empty("");
    CHECK(!mgrep::anyMatch(empty, make("")));

    mgrep::Options o;
    o.pattern = "x";
    o.invert = true;
    std::istringstream allX("x\nxx\n");
    CHECK(!mgrep::anyMatch(allX, mgrep::Matcher(o)));
}

static void testSpans() {
    using Spans = std::vector<std::pair<std::size_t, std::size_t>>;
    CHECK(make("ab").spans("abxab") == (Spans{{0, 2}, {3, 2}}));
    CHECK(make("aa").spans("aaaa") == (Spans{{0, 2}, {2, 2}}));  // non-overlapping
    CHECK(make("ab").spans("xyz").empty());
    CHECK(make("").spans("anything").empty());
    CHECK(make("AB", true).spans("ab Ab") == (Spans{{0, 2}, {3, 2}}));

    mgrep::Options o;
    o.pattern = "cat";
    o.wholeWord = true;
    CHECK(mgrep::Matcher(o).spans("cats cat bobcat cat") == (Spans{{5, 3}, {16, 3}}));
    o.wholeWord = false;
    o.wholeLine = true;
    CHECK(mgrep::Matcher(o).spans("cat") == (Spans{{0, 3}}));
    CHECK(mgrep::Matcher(o).spans("cat ").empty());
}

static void testOnlyMatching() {
    mgrep::Options o;
    o.pattern = "id";
    o.onlyMatching = true;
    o.ignoreCase = true;
    o.lineNumbers = true;
    std::istringstream in("ID=1 id=2\nnone\nuid\n");
    std::ostringstream out;
    CHECK(mgrep::scan(in, out, mgrep::Matcher(o), "f") == 2);  // counts lines
    CHECK(out.str() == "f:1:ID\nf:1:id\nf:3:id\n");

    o.invert = true;  // nothing to print for non-matching lines
    std::istringstream in2("a\nid\n");
    std::ostringstream out2;
    CHECK(mgrep::scan(in2, out2, mgrep::Matcher(o)) == 1);
    CHECK(out2.str().empty());
}

static std::string runScan(const mgrep::Options& o, const std::string& text,
                           const std::string& label = "") {
    std::istringstream in(text);
    std::ostringstream out;
    mgrep::scan(in, out, mgrep::Matcher(o), label);
    return out.str();
}

static void testAfterContext() {
    mgrep::Options o;
    o.pattern = "x";
    o.afterContext = 1;
    // Adjacent groups merge; a gap produces a "--" separator.
    CHECK(runScan(o, "x1\na\nx2\nb\nc\nx3\n") == "x1\na\nx2\nb\n--\nx3\n");

    o.lineNumbers = true;
    CHECK(runScan(o, "x\na\nb\n", "f") == "f:1:x\nf-2-a\n");

    // A match inside the trailing context is printed as a match and extends it.
    o.lineNumbers = false;
    o.afterContext = 2;
    CHECK(runScan(o, "x\nx\na\nb\nc\n") == "x\nx\na\nb\n");

    // -m stops after the trailing context of the last allowed match.
    o.maxCount = 1;
    CHECK(runScan(o, "x\nx\na\nx\n") == "x\nx\na\n");

    // Context is ignored with -c and -o.
    o.maxCount = 0;
    o.countOnly = true;
    CHECK(runScan(o, "x\na\n") == "1\n");
    o.countOnly = false;
    o.onlyMatching = true;
    CHECK(runScan(o, "ax\nb\n") == "x\n");
}

static void testBeforeContext() {
    mgrep::Options o;
    o.pattern = "x";
    o.beforeContext = 2;
    o.lineNumbers = true;
    CHECK(runScan(o, "a\nb\nc\nx\nd\n") == "2-b\n3-c\n4:x\n");
    // Leading context never repeats lines already printed, and gaps get "--".
    CHECK(runScan(o, "a\nx\nb\nx\nc\nd\ne\nf\nx\n") ==
          "1-a\n2:x\n3-b\n4:x\n--\n7-e\n8-f\n9:x\n");
    // Fewer lines than requested at the start of the input.
    CHECK(runScan(o, "x\n") == "1:x\n");
}

static void testBothContexts() {
    mgrep::Options o;
    o.pattern = "x";
    o.beforeContext = 1;
    o.afterContext = 1;
    CHECK(runScan(o, "a\nb\nx\nc\nd\ne\nx\nf\n", "f") ==
          "f-b\nf:x\nf-c\n--\nf-e\nf:x\nf-f\n");
    // Groups that touch are merged without a separator.
    CHECK(runScan(o, "x\na\nb\nx\n") == "x\na\nb\nx\n");
}

static void testGroupSeparator() {
    mgrep::Options o;
    o.pattern = "x";
    o.afterContext = 1;
    const std::string text = "x1\na\nb\nx2\nc\n";
    o.groupSeparator = "== next ==";
    CHECK(runScan(o, text) == "x1\na\n== next ==\nx2\nc\n");
    o.groupSeparator = "";  // an empty separator still prints a blank line
    CHECK(runScan(o, text) == "x1\na\n\nx2\nc\n");
    o.useGroupSeparator = false;
    CHECK(runScan(o, text) == "x1\na\nx2\nc\n");
    // Without context there are no groups, so no separator either.
    o.afterContext = 0;
    o.useGroupSeparator = true;
    o.groupSeparator = "--";
    CHECK(runScan(o, text) == "x1\nx2\n");
}

static void testMultiplePatterns() {
    using Spans = std::vector<std::pair<std::size_t, std::size_t>>;
    mgrep::Options o;
    o.pattern = "warn";
    o.morePatterns = {"error"};
    mgrep::Matcher m(o);
    CHECK(m.matches("warn: low disk"));
    CHECK(m.matches("error: full"));
    CHECK(!m.matches("info: ok"));
    CHECK(runScan(o, "warn\ninfo\nerror\n") == "warn\nerror\n");

    o.invert = true;  // -v drops lines matching any pattern
    CHECK(runScan(o, "warn\ninfo\nerror\n") == "info\n");

    // -o takes the leftmost match, preferring the longest at a position.
    mgrep::Options s;
    s.pattern = "ab";
    s.morePatterns = {"abc", "c", "d"};
    CHECK(mgrep::Matcher(s).spans("xabcd ab") == (Spans{{1, 3}, {4, 1}, {6, 2}}));

    // -w applies to each pattern separately.
    s.pattern = "cat";
    s.morePatterns = {"dog"};
    s.wholeWord = true;
    CHECK(mgrep::Matcher(s).spans("cats dog cat") == (Spans{{5, 3}, {9, 3}}));
    CHECK(!mgrep::Matcher(s).matches("cats dogs"));

    // -x needs some pattern to equal the whole line.
    s.wholeWord = false;
    s.wholeLine = true;
    CHECK(mgrep::Matcher(s).matches("dog"));
    CHECK(!mgrep::Matcher(s).matches("dog cat"));
}

static void testByteOffset() {
    mgrep::Options o;
    o.pattern = "x";
    o.byteOffset = true;
    // Offsets count every byte before the line, newlines included.
    CHECK(runScan(o, "ab\nx1\ncd\nzx\n") == "3:x1\n9:zx\n");
    // The offset comes after the label and the line number.
    o.lineNumbers = true;
    CHECK(runScan(o, "a\nx\n", "f") == "f:2:2:x\n");
    // Context lines use '-' for the offset too.
    o.lineNumbers = false;
    o.beforeContext = 1;
    CHECK(runScan(o, "abc\nx\n") == "0-abc\n4:x\n");
    // With -o the offset is that of each match.
    o.beforeContext = 0;
    o.onlyMatching = true;
    CHECK(runScan(o, "ab\naxbx\n") == "4:x\n6:x\n");
    // A last line without a trailing newline still gets the right offset.
    o.onlyMatching = false;
    CHECK(runScan(o, "a\nx") == "2:x\n");
}

static void testInitialTab() {
    mgrep::Options o;
    o.pattern = "x";
    o.initialTab = true;
    // No prefix: nothing to align, output is unchanged.
    CHECK(runScan(o, "x1\nab\n") == "x1\n");
    // The tab goes after every prefix, for matches and context alike.
    o.lineNumbers = true;
    o.afterContext = 1;
    CHECK(runScan(o, "x1\nab\n", "f") == "f:1:\tx1\nf-2-\tab\n");
    // -o parts are aligned the same way.
    o.afterContext = 0;
    o.onlyMatching = true;
    CHECK(runScan(o, "axbx\n") == "1:\tx\n1:\tx\n");
    // -c output has no line text, so it never gets a tab.
    o.onlyMatching = false;
    o.countOnly = true;
    CHECK(runScan(o, "x\nx\n", "f") == "f:2\n");
}

static void testNoPatterns() {
    mgrep::Options o;
    o.noPatterns = true;
    o.pattern = "ignored";
    CHECK(!mgrep::Matcher(o).matches("ignored"));
    CHECK(!mgrep::Matcher(o).matches(""));
    CHECK(mgrep::Matcher(o).spans("ignored").empty());
    o.invert = true;  // with -v every line is selected
    CHECK(runScan(o, "a\nb\n") == "a\nb\n");
}

static void testColor() {
    const std::string on = "\033[01;31m", off = "\033[m";
    mgrep::Options o;
    o.pattern = "ab";
    o.color = true;
    o.lineNumbers = true;
    o.afterContext = 1;
    std::istringstream in("xabyab\nzz\nnone\n");
    std::ostringstream out;
    CHECK(mgrep::scan(in, out, mgrep::Matcher(o)) == 1);
    // Both occurrences highlighted; the context line stays plain.
    CHECK(out.str() == "1:x" + on + "ab" + off + "y" + on + "ab" + off + "\n2-zz\n");

    o.lineNumbers = false;
    o.afterContext = 0;
    o.onlyMatching = true;
    std::istringstream in2("ab ab\n");
    std::ostringstream out2;
    mgrep::scan(in2, out2, mgrep::Matcher(o));
    CHECK(out2.str() == on + "ab" + off + "\n" + on + "ab" + off + "\n");

    o.onlyMatching = false;
    o.invert = true;  // inverted lines contain no match to highlight
    std::istringstream in3("ab\ncd\n");
    std::ostringstream out3;
    mgrep::scan(in3, out3, mgrep::Matcher(o));
    CHECK(out3.str() == "cd\n");
}

int main() {
    testLiteralMatch();
    testIgnoreCase();
    testScan();
    testScanWithLabel();
    testLineNumbers();
    testCountOnly();
    testInvert();
    testWholeWord();
    testWholeLine();
    testMaxCount();
    testAnyMatch();
    testSpans();
    testOnlyMatching();
    testAfterContext();
    testBeforeContext();
    testBothContexts();
    testGroupSeparator();
    testMultiplePatterns();
    testByteOffset();
    testInitialTab();
    testNoPatterns();
    testColor();
    std::cout << (checks - failures) << "/" << checks << " checks passed\n";
    return failures == 0 ? 0 : 1;
}
