// mgrep: print lines that contain a pattern.
//
//   mgrep [-bicnovwxlLqrsHhTZ] [-m NUM] [-A NUM] [-B NUM] [-C NUM]
//         {PATTERN | -e PATTERN... | -f FILE...} [FILE...]
//
// With no FILE (or FILE "-") standard input is read. When more than one file
// is given each output line is prefixed with its file name (-H forces the
// prefix, -h suppresses it). -l / -L print
// only the names of files that do / do not contain a selected line, and -q
// prints nothing at all, exiting 0 at the first selected line.
// -s hides "cannot open" messages (the exit status still reports them).
// -r searches directories recursively (the current directory when no FILE is
// given); without it a directory argument is reported as an error.
// -f FILE reads one pattern per line from FILE ("-" for standard input).
// --include=GLOB / --exclude=GLOB filter the files -r finds by base name, and
// --exclude-dir=GLOB stops -r descending into matching directories.
// --exclude-from=FILE adds one --exclude glob per non-blank line of FILE.
// --color[=always|never|auto] highlights matched text (auto: only on a tty).
// -Z / --null ends each file name printed by -l / -L with a NUL byte
// instead of a newline, for xargs -0.
// --label=NAME is the name shown for standard input instead of
// "(standard input)".
// --group-separator=SEP / --no-group-separator replace or drop the "--" line
// printed between non-adjacent context groups.
// Exit status: 0 if any line matched, 1 if none did, 2 on usage or I/O error.

#include "grep.hpp"

#include <algorithm>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>

#include <unistd.h>

namespace {

enum class ListMode { None, WithMatch, WithoutMatch };

constexpr const char* kUsage =
    "usage: mgrep [-bicnovwxlLqrsHhTZ] [-m NUM] [-A NUM] [-B NUM] [-C NUM]\n"
    "             {PATTERN | -e PATTERN... | -f FILE...} [FILE...]\n";

void usage() { std::cerr << kUsage; }

// Full option summary for --help, written to standard output.
void help() {
    std::cout << kUsage
              << "\nPrint lines of each FILE (standard input for - or none) that contain PATTERN.\n\n"
                 "  -e PAT  add a pattern (repeatable)     -f FILE read patterns from FILE\n"
                 "  -i      ignore case                    -v      select non-matching lines\n"
                 "  -w      match whole words              -x      match whole lines\n"
                 "  -n      prefix line numbers            -b      prefix byte offsets\n"
                 "  -c      print match counts             -o      print only the matched text\n"
                 "  -m NUM  stop after NUM matches         -A/-B/-C NUM  context after/before/both\n"
                 "  -NUM    same as -C NUM                 -T      tab before line text (after prefixes)\n"
                 "  -l / -L list files with / without a match\n"
                 "  -Z, --null  end -l / -L file names with NUL, not newline\n"
                 "  -H / -h always / never prefix file names\n"
                 "  -r      search directories recursively -q      quiet, exit status only\n"
                 "  -s      hide file error messages       --help  show this help\n"
                 "  --include=GLOB  with -r, only search files whose name matches GLOB\n"
                 "  --exclude=GLOB  with -r, skip files whose name matches GLOB\n"
                 "  --exclude-dir=GLOB  with -r, skip directories whose name matches GLOB\n"
                 "  --exclude-from=FILE with -r, skip files matching any glob listed in FILE\n"
                 "  --color[=WHEN]  highlight matches; WHEN is always, never or auto (default)\n"
                 "  --label=NAME    show NAME instead of (standard input)\n"
                 "  --group-separator=SEP  print SEP between context groups (default --)\n"
                 "  --no-group-separator   print nothing between context groups\n"
                 "\nLong forms: --ignore-case --line-number --byte-offset --count --invert-match\n"
                 "  --word-regexp --line-regexp --only-matching --files-with-matches\n"
                 "  --files-without-match --quiet/--silent --no-messages --recursive\n"
                 "  --with-filename --no-filename --initial-tab\n"
                 "  --regexp=PAT --file=FILE --max-count=NUM\n"
                 "  --after-context=NUM --before-context=NUM --context=NUM\n"
                 "\nExit status: 0 if a line was selected, 1 if none, 2 on error.\n";
}

// GNU-style long names for the single-letter switches. main() rewrites a
// matching argument to its short form before parsing it.
struct LongFlag {
    const char* name;
    char letter;
};
constexpr LongFlag kLongFlags[] = {
    {"--ignore-case", 'i'},      {"--line-number", 'n'},        {"--byte-offset", 'b'},
    {"--count", 'c'},            {"--invert-match", 'v'},       {"--word-regexp", 'w'},
    {"--line-regexp", 'x'},      {"--only-matching", 'o'},      {"--files-with-matches", 'l'},
    {"--files-without-match", 'L'}, {"--quiet", 'q'},           {"--silent", 'q'},
    {"--no-messages", 's'},      {"--recursive", 'r'},          {"--with-filename", 'H'},
    {"--no-filename", 'h'},        {"--initial-tab", 'T'},
};

// The short letter for a long switch name, or '\0' if there is none.
char longFlagLetter(const std::string& arg) {
    for (const auto& f : kLongFlags)
        if (arg == f.name) return f.letter;
    return '\0';
}

// Long options that take a value, written --name=VALUE, and the short option
// they stand for.
constexpr LongFlag kLongValues[] = {
    {"--regexp=", 'e'},        {"--file=", 'f'},           {"--max-count=", 'm'},
    {"--after-context=", 'A'}, {"--before-context=", 'B'}, {"--context=", 'C'},
};

// If arg is one of kLongValues, stores its letter and value and returns true.
bool splitLongValue(const std::string& arg, char& letter, std::string& value) {
    for (const auto& f : kLongValues) {
        const std::string prefix = f.name;
        if (arg.compare(0, prefix.size(), prefix) == 0) {
            letter = f.letter;
            value = arg.substr(prefix.size());
            return true;
        }
    }
    return false;
}

// Parses a non-negative decimal count; returns false on anything else.
bool parseCount(const std::string& s, std::size_t& out) {
    if (s.empty() || s.find_first_not_of("0123456789") != std::string::npos) return false;
    out = std::strtoull(s.c_str(), nullptr, 10);
    return true;
}

// Appends every line of the named file ("-" = standard input) to patterns,
// dropping a trailing '\r' so files with CRLF endings work. Returns false if
// the file cannot be opened.
bool readPatternFile(const std::string& name, std::vector<std::string>& patterns) {
    std::ifstream file;
    if (name != "-") {
        file.open(name);
        if (!file) return false;
    }
    std::istream& in = name == "-" ? std::cin : file;
    std::string line;
    while (std::getline(in, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        patterns.push_back(line);
    }
    return true;
}

// Shell-style wildcard match of the whole text: '*' matches any run of
// characters, '?' any single character, everything else itself.
bool globMatch(const std::string& glob, const std::string& text) {
    std::size_t g = 0, t = 0, starG = std::string::npos, starT = 0;
    while (t < text.size()) {
        if (g < glob.size() && (glob[g] == '?' || glob[g] == text[t])) {
            ++g;
            ++t;
        } else if (g < glob.size() && glob[g] == '*') {
            starG = g++;
            starT = t;
        } else if (starG != std::string::npos) {
            g = starG + 1;  // let the last '*' swallow one more character
            t = ++starT;
        } else {
            return false;
        }
    }
    while (g < glob.size() && glob[g] == '*') ++g;
    return g == glob.size();
}

// --include / --exclude globs applied to base names of files found by -r,
// and --exclude-dir globs applied to the directories it walks into.
struct FileFilter {
    std::vector<std::string> include, exclude, excludeDir;

    bool skipsDir(const std::string& baseName) const {
        for (const auto& g : excludeDir)
            if (globMatch(g, baseName)) return true;
        return false;
    }

    bool accepts(const std::string& baseName) const {
        for (const auto& g : exclude)
            if (globMatch(g, baseName)) return false;
        if (include.empty()) return true;
        for (const auto& g : include)
            if (globMatch(g, baseName)) return true;
        return false;
    }
};

// Appends name to out, or with recursive and a directory, every regular file
// below it that filter accepts, in sorted order (so output is deterministic).
// Unreadable subdirectories are skipped. Files named directly are never filtered.
void expand(const std::string& name, bool recursive, const FileFilter& filter,
            std::vector<std::string>& out) {
    namespace fs = std::filesystem;
    std::error_code ec;
    if (!recursive || name == "-" || !fs::is_directory(name, ec)) {
        out.push_back(name);
        return;
    }
    std::vector<std::string> found;
    for (fs::recursive_directory_iterator it(name, fs::directory_options::skip_permission_denied, ec), end;
         !ec && it != end; it.increment(ec)) {
        if (it->is_directory(ec) && filter.skipsDir(it->path().filename().string())) {
            it.disable_recursion_pending();
            continue;
        }
        if (it->is_regular_file(ec) && filter.accepts(it->path().filename().string()))
            found.push_back(it->path().string());
    }
    std::sort(found.begin(), found.end());
    out.insert(out.end(), found.begin(), found.end());
}

}  // namespace

int main(int argc, char** argv) {
    mgrep::Options opts;
    ListMode list = ListMode::None;
    bool quiet = false;
    bool noMessages = false;  // -s
    bool recursive = false;   // -r
    FileFilter filter;        // --include / --exclude
    enum class Names { Auto, Always, Never } names = Names::Auto;
    std::vector<std::string> patterns;  // from -e and -f
    bool patternOption = false;         // -e or -f given: no positional pattern
    std::string stdinName = "(standard input)";  // --label
    char nameEnd = '\n';                         // -Z / --null: '\0'
    int i = 1;
    for (; i < argc; ++i) {
        std::string arg = argv[i];
        if (arg == "--") {
            ++i;
            break;
        }
        if (arg == "--help") {
            help();
            return 0;
        }
        if (arg.rfind("--include=", 0) == 0 || arg.rfind("--exclude=", 0) == 0 ||
            arg.rfind("--exclude-dir=", 0) == 0) {
            const std::size_t eq = arg.find('=');
            const std::string key = arg.substr(2, eq - 2);
            std::string glob = arg.substr(eq + 1);
            if (glob.empty()) {
                std::cerr << "mgrep: --" << key << " needs a pattern\n";
                usage();
                return 2;
            }
            auto& list = key == "include" ? filter.include
                       : key == "exclude" ? filter.exclude
                                          : filter.excludeDir;
            list.push_back(glob);
            continue;
        }
        if (arg.rfind("--exclude-from=", 0) == 0) {
            // One glob per line, like a minimal .gitignore: blank lines and
            // lines starting with '#' are skipped, a trailing '\r' dropped.
            const std::string name = arg.substr(15);
            std::vector<std::string> globs;
            if (name.empty() || !readPatternFile(name, globs)) {
                std::cerr << "mgrep: " << (name.empty() ? "--exclude-from needs a file"
                                                        : name + ": cannot open exclude file")
                          << '\n';
                return 2;
            }
            for (const auto& g : globs)
                if (!g.empty() && g[0] != '#') filter.exclude.push_back(g);
            continue;
        }
        if (arg == "--color" || arg == "--colour" || arg.rfind("--color=", 0) == 0 ||
            arg.rfind("--colour=", 0) == 0) {
            const std::size_t eq = arg.find('=');
            const std::string when = eq == std::string::npos ? "auto" : arg.substr(eq + 1);
            if (when == "always") {
                opts.color = true;
            } else if (when == "never") {
                opts.color = false;
            } else if (when == "auto") {
                opts.color = isatty(STDOUT_FILENO) != 0;
            } else {
                std::cerr << "mgrep: --color takes always, never or auto\n";
                usage();
                return 2;
            }
            continue;
        }
        if (arg == "--null") {
            nameEnd = '\0';
            continue;
        }
        if (arg.rfind("--group-separator=", 0) == 0) {
            opts.groupSeparator = arg.substr(18);  // may be empty: a blank line
            opts.useGroupSeparator = true;
            continue;
        }
        if (arg == "--no-group-separator") {
            opts.useGroupSeparator = false;
            continue;
        }
        if (arg.rfind("--label=", 0) == 0) {
            stdinName = arg.substr(8);  // may be empty, like grep
            continue;
        }
        if (const char letter = longFlagLetter(arg)) arg = std::string("-") + letter;
        char valueLetter = '\0';
        std::string longValue;
        if (splitLongValue(arg, valueLetter, longValue)) {
            if (longValue.empty()) {
                if (valueLetter == 'e') {
                    patterns.push_back("");  // --regexp= is the empty pattern
                    patternOption = true;
                    continue;
                }
                std::cerr << "mgrep: " << arg << " needs a value\n";
                usage();
                return 2;
            }
            // "-mVALUE" etc.: the short parser takes the rest of the argument.
            arg = std::string("-") + valueLetter + longValue;
        }
        if (arg.size() > 2 && arg[0] == '-' && arg[1] == '-') {
            std::cerr << "mgrep: unknown option " << arg << '\n';
            usage();
            return 2;
        }
        if (arg.size() < 2 || arg[0] != '-') break;
        for (std::size_t j = 1; j < arg.size(); ++j) {
            switch (arg[j]) {
                case 'i': opts.ignoreCase = true; break;
                case 'n': opts.lineNumbers = true; break;
                case 'b': opts.byteOffset = true; break;
                case 'c': opts.countOnly = true; break;
                case 'v': opts.invert = true; break;
                case 'w': opts.wholeWord = true; break;
                case 'x': opts.wholeLine = true; break;
                case 'o': opts.onlyMatching = true; break;
                case 'l': list = ListMode::WithMatch; break;
                case 'L': list = ListMode::WithoutMatch; break;
                case 'q': quiet = true; break;
                case 's': noMessages = true; break;
                case 'r': recursive = true; break;
                case 'H': names = Names::Always; break;
                case 'h': names = Names::Never; break;
                case 'Z': nameEnd = '\0'; break;
                case 'T': opts.initialTab = true; break;
                case 'e':
                case 'f': {
                    // Like -m, the value is the rest of the argument or the next one.
                    const char opt = arg[j];
                    std::string value;
                    if (j + 1 < arg.size()) {
                        value = arg.substr(j + 1);
                    } else if (i + 1 < argc) {
                        value = argv[++i];
                    } else {
                        std::cerr << "mgrep: -" << opt << " needs "
                                  << (opt == 'e' ? "a pattern" : "a file") << '\n';
                        usage();
                        return 2;
                    }
                    if (opt == 'e') {
                        patterns.push_back(value);
                    } else if (!readPatternFile(value, patterns)) {
                        std::cerr << "mgrep: " << value << ": cannot open pattern file\n";
                        return 2;
                    }
                    patternOption = true;
                    j = arg.size();
                    break;
                }
                case 'm':
                case 'A':
                case 'B':
                case 'C': {
                    // The count is the rest of this argument (-m3) or the next one (-m 3).
                    const char opt = arg[j];
                    std::string value = arg.substr(j + 1);
                    if (value.empty() && i + 1 < argc) value = argv[++i];
                    std::size_t n = 0;
                    bool ok = parseCount(value, n);
                    if (opt == 'm') {
                        ok = ok && n > 0;
                        opts.maxCount = n;
                    } else {
                        if (opt != 'B') opts.afterContext = n;
                        if (opt != 'A') opts.beforeContext = n;
                    }
                    if (!ok) {
                        std::cerr << "mgrep: -" << opt << " needs a "
                                  << (opt == 'm' ? "positive" : "non-negative") << " number\n";
                        usage();
                        return 2;
                    }
                    j = arg.size();  // the value consumed the rest of the argument
                    break;
                }
                case '0': case '1': case '2': case '3': case '4':
                case '5': case '6': case '7': case '8': case '9': {
                    // -NUM is shorthand for -C NUM; the digits end at the
                    // first non-digit, so -2n and -n2 both work.
                    std::size_t end = j;
                    while (end < arg.size() && arg[end] >= '0' && arg[end] <= '9') ++end;
                    std::size_t n = 0;
                    if (!parseCount(arg.substr(j, end - j), n)) {
                        std::cerr << "mgrep: -" << arg.substr(j, end - j)
                                  << " is not a valid context length\n";
                        usage();
                        return 2;
                    }
                    opts.afterContext = n;
                    opts.beforeContext = n;
                    j = end - 1;
                    break;
                }
                default:
                    std::cerr << "mgrep: unknown option -" << arg[j] << '\n';
                    usage();
                    return 2;
            }
        }
    }
    if (!patternOption) {
        if (i >= argc) {
            usage();
            return 2;
        }
        patterns.push_back(argv[i++]);
    }
    if (patterns.empty()) {
        opts.noPatterns = true;  // -f of an empty file matches nothing
    } else {
        opts.pattern = patterns.front();
        opts.morePatterns.assign(patterns.begin() + 1, patterns.end());
    }
    std::vector<std::string> args(argv + i, argv + argc);
    if (args.empty()) args.push_back(recursive ? "." : "-");
    std::vector<std::string> files;
    for (const std::string& a : args) expand(a, recursive, filter, files);

    mgrep::Matcher matcher(opts);
    // With -r names are shown by default even if only one file turned up.
    bool showNames = names == Names::Auto ? files.size() > 1 || recursive
                                          : names == Names::Always;
    bool anyMatch = false, hadError = false;
    for (const std::string& name : files) {
        std::string label = showNames ? (name == "-" ? stdinName : name) : "";
        std::ifstream file;
        if (name != "-") {
            std::error_code ec;
            if (std::filesystem::is_directory(name, ec)) {
                if (!noMessages) std::cerr << "mgrep: " << name << ": is a directory\n";
                hadError = true;
                continue;
            }
            file.open(name);
            if (!file) {
                if (!noMessages) std::cerr << "mgrep: " << name << ": cannot open file\n";
                hadError = true;
                continue;
            }
        }
        std::istream& in = name == "-" ? std::cin : file;
        if (quiet) {
            // A match settles the answer, so skip the remaining files (even
            // after an earlier open error, like grep -q).
            if (mgrep::anyMatch(in, matcher)) return 0;
            continue;
        }
        if (list != ListMode::None) {
            // -l succeeds when some file matched, -L when some file did not.
            bool found = mgrep::anyMatch(in, matcher);
            if (found == (list == ListMode::WithMatch)) {
                std::cout << (name == "-" ? stdinName : name) << nameEnd;
                anyMatch = true;
            }
            continue;
        }
        anyMatch |= mgrep::scan(in, std::cout, matcher, label) > 0;
    }
    if (hadError) return 2;
    return anyMatch ? 0 : 1;
}
