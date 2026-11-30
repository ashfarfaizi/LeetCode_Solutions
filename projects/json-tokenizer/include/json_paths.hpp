#pragma once

#include <cctype>
#include <cstddef>
#include <string>
#include <string_view>
#include <utility>
#include <variant>
#include <vector>

#include "json_format.hpp"
#include "json_tokenizer.hpp"
#include "json_validate.hpp"

namespace jt {

// One scalar (or empty container) in a document and where it lives.
struct PathEntry {
    std::string path;   // jq-style: ".", ".a.b", ".a[0]", ".[\"odd key\"]"
    std::string value;  // JSON text of the value, e.g. 1, "x", true, {}, []
};

// Path component for an object key: ".key" when the key is a plain
// identifier ([A-Za-z_][A-Za-z0-9_]*), otherwise [<json string>].
inline std::string key_component(std::string_view key) {
    bool plain = !key.empty() && (std::isalpha(static_cast<unsigned char>(key[0])) || key[0] == '_');
    for (char c : key)
        if (!std::isalnum(static_cast<unsigned char>(c)) && c != '_') plain = false;
    if (plain) return "." + std::string(key);
    return "[" + escape_string(key) + "]";
}

// Validates src and lists every leaf value with its path, in document order
// (like `jq -c 'paths(scalars)'` but also reporting empty {} and []).
// A scalar document yields a single entry with path ".".
inline std::vector<PathEntry> flatten(std::string_view src) {
    validate(src);
    std::vector<Token> toks = tokenize(src);
    // Each open container remembers the path prefix and, for arrays, the
    // index of the next element; pending_key is the key just read in an object.
    struct Frame {
        std::string prefix;
        bool is_array;
        std::size_t next_index = 0;
    };
    std::vector<Frame> stack;
    std::vector<PathEntry> out;
    std::string pending_key;

    // Path of the value starting at the current token.
    auto here = [&]() -> std::string {
        if (stack.empty()) return "";
        Frame& f = stack.back();
        std::string part = f.is_array ? "[" + std::to_string(f.next_index++) + "]"
                                      : key_component(pending_key);
        // jq writes .[0] and .["k"] at the root, but .a[0] below it.
        if (f.prefix.empty() && part[0] == '[') return "." + part;
        return f.prefix + part;
    };
    auto shown = [](const std::string& p) { return p.empty() ? std::string(".") : p; };

    for (std::size_t i = 0; i + 1 < toks.size(); ++i) {
        const Token& t = toks[i];
        switch (t.type) {
            case TokenType::LBrace:
            case TokenType::LBracket: {
                std::string p = here();
                TokenType close = t.type == TokenType::LBrace ? TokenType::RBrace : TokenType::RBracket;
                if (toks[i + 1].type == close) {
                    out.push_back({shown(p), t.type == TokenType::LBrace ? "{}" : "[]"});
                    ++i;
                } else {
                    stack.push_back({p, t.type == TokenType::LBracket});
                }
                break;
            }
            case TokenType::RBrace:
            case TokenType::RBracket:
                stack.pop_back();
                break;
            case TokenType::Comma:
                break;
            case TokenType::Colon:
                break;
            case TokenType::String:
                if (toks[i + 1].type == TokenType::Colon) {
                    pending_key = t.value;
                    break;
                }
                [[fallthrough]];
            default:
                out.push_back({shown(here()), token_text(t)});
        }
    }
    return out;
}

}  // namespace jt
