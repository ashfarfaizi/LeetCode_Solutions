#pragma once
// Core of mini-grep: decide whether a line matches and scan whole streams.

#include <istream>
#include <cstddef>
#include <ostream>
#include <string>
#include <utility>
#include <vector>

namespace mgrep {

struct Options {
    std::string pattern;
    std::vector<std::string> morePatterns;  // extra patterns (-e); any may match
    bool noPatterns = false;   // ignore pattern/morePatterns: nothing matches (-f of an empty file)
    bool ignoreCase = false;
    bool invert = false;       // select lines that do NOT match
    bool wholeWord = false;    // match only where bounded by non-word chars
    bool wholeLine = false;    // the entire line must equal the pattern
    bool lineNumbers = false;  // prefix matches with their 1-based line number
    bool byteOffset = false;   // prefix output with its 0-based byte offset (-b)
    bool initialTab = false;   // put a tab between any prefix and the line text (-T)
    bool countOnly = false;    // print only the number of matching lines
    bool onlyMatching = false; // print each matched part, not the whole line
    std::size_t maxCount = 0;  // stop after this many matching lines (0 = no limit)
    std::size_t afterContext = 0;   // non-matching lines to print after each match
    std::size_t beforeContext = 0;  // non-matching lines to print before each match
    bool color = false;        // wrap matched text in ANSI bold red (--color)
    std::string groupSeparator = "--";  // line between non-adjacent context groups
    bool useGroupSeparator = true;      // false: print nothing between groups
};

class Matcher {
public:
    explicit Matcher(Options opts);

    // True if line is selected: it contains the pattern or any of
    // morePatterns (as a whole word when wholeWord is set), negated when
    // invert is set.
    bool matches(const std::string& line) const;

    // Start/length of every non-overlapping occurrence of any pattern in line,
    // left to right, honouring ignoreCase, wholeWord and wholeLine (but not
    // invert). Where several patterns match at the same place the longest
    // wins. Empty patterns yield no spans.
    std::vector<std::pair<std::size_t, std::size_t>> spans(const std::string& line) const;

    const Options& options() const { return opts_; }

private:
    bool contains(const std::string& hay, const std::string& needle) const;
    static bool wordBounded(const std::string& hay, std::size_t pos, std::size_t len);
    // Earliest valid occurrence of needle in hay at or after from (npos if none).
    std::size_t findFrom(const std::string& hay, const std::string& needle,
                         std::size_t from) const;

    Options opts_;
    std::vector<std::string> needles_;  // all patterns, lowercased when ignoreCase
};

// Reads in line by line and writes every matching line to out, prefixed with
// "label:" when label is non-empty and "N:" when lineNumbers is set. With
// onlyMatching (and not invert) each matched span is written on its own line
// with the same prefixes instead of the whole line. With
// countOnly, writes just "label:count" (or "count") instead. Reading stops
// once maxCount lines have matched (when maxCount > 0), after printing any
// trailing context. With afterContext / beforeContext each match is followed /
// preceded by up to that many further lines (never repeating a line), prefixed with "label-" and "N-" instead of ':'; groups
// that are not adjacent are separated by a groupSeparator line ("--" by
// default; nothing at all when useGroupSeparator is false). Context is ignored with
// countOnly and onlyMatching. With byteOffset each output line is also
// prefixed (after the line number) with the 0-based byte offset in the input
// of the line, or of the match itself with onlyMatching. With color, every
// matched span in a selected line (or each -o part) is wrapped in the ANSI
// sequence ESC[01;31m ... ESC[m; context and inverted lines are left plain.
// With initialTab, a tab separates the prefixes (if any) from the text so
// that line contents start on a tab stop.
// Returns the number of matching lines.
std::size_t scan(std::istream& in, std::ostream& out, const Matcher& m,
                 const std::string& label = "");

// True if any line read from in is selected by m. Stops reading at the first
// selected line, which is what -l and -L need.
bool anyMatch(std::istream& in, const Matcher& m);

}  // namespace mgrep
