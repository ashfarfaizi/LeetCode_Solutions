// jtok: print the tokens of a JSON document, or just check that it is valid.
//
//   jtok [--comments] [--strict] [--sort-keys] [--max-depth=N] [--check | --minify | --pretty[=N] | --stats | --paths | --get=PATH | --keys=PATH | --length=PATH | --type=PATH] [FILE]
//
// Reads FILE, or standard input when it is omitted or "-".
//
// Exit status: 0 = ok, 1 = invalid JSON, 2 = usage or I/O error,
// 3 = --get found no value at PATH, --keys found no object there, or
//     --length found no array or object there, or --type found no value.

#include "json_comments.hpp"
#include "json_format.hpp"
#include "json_lint.hpp"
#include "json_paths.hpp"
#include "json_stats.hpp"
#include "json_tokenizer.hpp"
#include "json_validate.hpp"

#include <cstdio>
#include <fstream>
#include <iostream>
#include <iterator>
#include <sstream>
#include <string>

namespace {

void usage(std::FILE* out) {
    std::fprintf(out,
                 "usage: jtok [--comments] [--strict] [--sort-keys] [--max-depth=N] [--check | --minify | --pretty[=N] | --stats | --paths | --get=PATH | --keys=PATH | --length=PATH | --type=PATH] [FILE]\n"
                 "  Prints one token per line as LINE:COL TYPE VALUE.\n"
                 "  --check       only validate; print nothing on success\n"
                 "  --minify      print the document without insignificant whitespace\n"
                 "  --pretty[=N]  print the document indented by N spaces (default 2)\n"
                 "  --stats       print counts of each kind of value and the maximum depth\n"
                 "  --paths       print every leaf value as PATH = VALUE (jq-style paths)\n"
                 "  --get=PATH    print the value at PATH (as printed by --paths) as compact JSON\n"
                 "  --keys=PATH   print the keys of the object at PATH, one JSON string per line\n"
                 "  --length=PATH print the number of elements/members of the array/object at PATH\n"
                 "  --type=PATH   print the type of the value at PATH (object, array, string, ...)\n"
                 "  --comments    allow // and /* */ comments (JSONC); they are dropped\n"
                 "  --strict      reject objects that repeat a key\n"
                 "  --sort-keys   order object members by key (with --minify, --pretty or --get)\n"
                 "  --max-depth=N reject documents nested more than N levels deep\n"
                 "  -h, --help\n");
}

}  // namespace

int main(int argc, char** argv) {
    enum class Mode { Tokens, Check, Minify, Pretty, Stats, Paths, Get, Keys, Length, Type };
    Mode mode = Mode::Tokens;
    unsigned indent = 2;
    bool allow_comments = false;
    bool strict = false;
    bool sort = false;
    std::size_t max_depth = 0;  // 0 = unlimited
    std::string get_path;
    auto set_mode = [&](Mode m, const std::string& arg) {
        if (mode != Mode::Tokens && mode != m) {
            std::fprintf(stderr, "jtok: '%s' conflicts with an earlier mode option\n", arg.c_str());
            return false;
        }
        mode = m;
        return true;
    };
    std::string path = "-";
    bool have_path = false;
    for (int i = 1; i < argc; ++i) {
        std::string arg = argv[i];
        if (arg == "--check" || arg == "--minify" || arg == "--pretty" || arg == "--stats" ||
            arg == "--paths") {
            Mode m = arg == "--check"    ? Mode::Check
                     : arg == "--minify" ? Mode::Minify
                     : arg == "--stats"  ? Mode::Stats
                     : arg == "--paths"  ? Mode::Paths
                                         : Mode::Pretty;
            if (!set_mode(m, arg)) return 2;
        } else if (arg == "--comments") {
            allow_comments = true;
        } else if (arg == "--strict") {
            strict = true;
        } else if (arg == "--sort-keys") {
            sort = true;
        } else if (arg.rfind("--pretty=", 0) == 0) {
            std::string n = arg.substr(9);
            if (n.empty() || n.size() > 2 || n.find_first_not_of("0123456789") != std::string::npos) {
                std::fprintf(stderr, "jtok: invalid indent '%s' (expected 0-99)\n", n.c_str());
                return 2;
            }
            indent = static_cast<unsigned>(std::stoul(n));
            if (!set_mode(Mode::Pretty, arg)) return 2;
        } else if (arg.rfind("--get=", 0) == 0 || arg.rfind("--keys=", 0) == 0 ||
                   arg.rfind("--length=", 0) == 0 || arg.rfind("--type=", 0) == 0) {
            Mode m = arg[2] == 'g' ? Mode::Get
                   : arg[2] == 'k' ? Mode::Keys
                   : arg[2] == 'l' ? Mode::Length
                                   : Mode::Type;
            get_path = arg.substr(arg.find('=') + 1);
            if (get_path.empty() || get_path[0] != '.') {
                std::fprintf(stderr, "jtok: invalid path '%s' (paths start with '.')\n", get_path.c_str());
                return 2;
            }
            if (!set_mode(m, arg)) return 2;
        } else if (arg.rfind("--max-depth=", 0) == 0) {
            std::string n = arg.substr(12);
            if (n.empty() || n.size() > 6 || n.find_first_not_of("0123456789") != std::string::npos ||
                std::stoul(n) == 0) {
                std::fprintf(stderr, "jtok: invalid depth '%s' (expected 1-999999)\n", n.c_str());
                return 2;
            }
            max_depth = std::stoul(n);
        } else if (arg == "-h" || arg == "--help") {
            usage(stdout);
            return 0;
        } else if (arg.size() > 1 && arg[0] == '-') {
            std::fprintf(stderr, "jtok: unknown option '%s'\n", arg.c_str());
            usage(stderr);
            return 2;
        } else if (have_path) {
            std::fprintf(stderr, "jtok: only one input file is supported\n");
            return 2;
        } else {
            path = arg;
            have_path = true;
        }
    }

    if (sort && mode != Mode::Minify && mode != Mode::Pretty && mode != Mode::Get) {
        std::fprintf(stderr, "jtok: --sort-keys needs --minify, --pretty or --get\n");
        return 2;
    }

    std::string text;
    if (path == "-") {
        text.assign(std::istreambuf_iterator<char>(std::cin), std::istreambuf_iterator<char>());
    } else {
        std::ifstream in(path, std::ios::binary);
        if (!in) {
            std::fprintf(stderr, "jtok: cannot open '%s'\n", path.c_str());
            return 2;
        }
        std::ostringstream ss;
        ss << in.rdbuf();
        text = ss.str();
    }
    const char* name = path == "-" ? "<stdin>" : path.c_str();

    try {
        if (allow_comments) text = jt::strip_comments(text);
        // Enforce the depth limit up front so every mode rejects the same
        // documents with the same error position.
        if (max_depth) jt::validate(text, max_depth);
        if (strict) {
            auto dups = jt::find_duplicate_keys(text);
            for (const auto& d : dups)
                std::fprintf(stderr,
                             "%s:%zu:%zu: error: duplicate key %s at %s (first defined at line %zu, column %zu)\n",
                             name, d.line, d.column, jt::escape_string(d.key).c_str(), d.path.c_str(),
                             d.first_line, d.first_column);
            if (!dups.empty()) return 1;
        }
        // Reordering keeps array indices, so --get paths mean the same thing.
        if (sort) text = jt::sort_keys(text);
        if (mode == Mode::Minify) {
            std::printf("%s\n", jt::minify(text).c_str());
            return 0;
        }
        if (mode == Mode::Pretty) {
            std::printf("%s\n", jt::pretty(text, indent).c_str());
            return 0;
        }
        if (mode == Mode::Stats) {
            jt::Stats st = jt::stats(text);
            std::printf("objects   %zu\narrays    %zu\nkeys      %zu\nstrings   %zu\n"
                        "numbers   %zu\nbooleans  %zu\nnulls     %zu\nmax_depth %zu\n",
                        st.objects, st.arrays, st.keys, st.strings, st.numbers, st.booleans,
                        st.nulls, st.max_depth);
            return 0;
        }
        if (mode == Mode::Paths) {
            for (const auto& e : jt::flatten(text))
                std::printf("%s = %s\n", e.path.c_str(), e.value.c_str());
            return 0;
        }
        if (mode == Mode::Get) {
            auto value = jt::select(text, get_path);
            if (!value) {
                std::fprintf(stderr, "%s: no value at %s\n", name, get_path.c_str());
                return 3;
            }
            std::printf("%s\n", value->c_str());
            return 0;
        }
        if (mode == Mode::Keys) {
            auto names = jt::keys(text, get_path);
            if (!names) {
                std::fprintf(stderr, "%s: no object at %s\n", name, get_path.c_str());
                return 3;
            }
            // Print keys as JSON strings so names with spaces or newlines
            // stay one per line and can be pasted back into a path.
            for (const auto& k : *names) std::printf("%s\n", jt::escape_string(k).c_str());
            return 0;
        }
        if (mode == Mode::Length) {
            auto n = jt::length(text, get_path);
            if (!n) {
                std::fprintf(stderr, "%s: no array or object at %s\n", name, get_path.c_str());
                return 3;
            }
            std::printf("%zu\n", *n);
            return 0;
        }
        if (mode == Mode::Type) {
            auto ty = jt::type_of(text, get_path);
            if (!ty) {
                std::fprintf(stderr, "%s: no value at %s\n", name, get_path.c_str());
                return 3;
            }
            std::printf("%s\n", ty->c_str());
            return 0;
        }
        jt::validate(text);
        if (mode == Mode::Check) return 0;
        jt::Tokenizer lexer(text);
        for (auto tok = lexer.next(); tok.type != jt::TokenType::End; tok = lexer.next()) {
            std::string value = jt::token_text(tok);
            std::printf("%zu:%zu %s %s\n", tok.line, tok.column, jt::type_name(tok.type), value.c_str());
        }
    } catch (const jt::TokenizeError& e) {
        std::fprintf(stderr, "%s:%zu:%zu: error: %s\n", name, e.line(), e.column(), e.what());
        return 1;
    }
    return 0;
}
