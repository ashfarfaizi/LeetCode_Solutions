#pragma once

#include <cstddef>
#include <map>
#include <string>
#include <string_view>
#include <vector>

#include "json_paths.hpp"
#include "json_tokenizer.hpp"
#include "json_validate.hpp"

namespace jt {

// An object key that appears more than once in the same object. RFC 8259
// only says names "SHOULD be unique", and parsers disagree on which value
// wins, so repeated keys are a common source of silent config bugs.
struct DuplicateKey {
    std::string key;          // decoded key text
    std::string path;         // jq-style path of the repeated member, e.g. .a.b
    std::size_t line, column;          // position of the repeated key
    std::size_t first_line, first_column;  // position of its first occurrence
};

// Validates src and reports every repeated key, in document order. Keys are
// compared after escape decoding, so "a" and "a" count as the same key.
inline std::vector<DuplicateKey> find_duplicate_keys(std::string_view src) {
    validate(src);
    std::vector<Token> toks = tokenize(src);
    struct Frame {
        std::string prefix;
        bool is_array;
        std::size_t next_index = 0;
        std::map<std::string, const Token*> seen;  // objects only
    };
    std::vector<Frame> stack;
    std::vector<DuplicateKey> out;
    std::string pending_key;

    // Path of the value that starts at the current token (same rules as flatten).
    auto here = [&]() -> std::string {
        if (stack.empty()) return "";
        Frame& f = stack.back();
        std::string part = f.is_array ? "[" + std::to_string(f.next_index++) + "]"
                                      : key_component(pending_key);
        if (f.prefix.empty() && part[0] == '[') return "." + part;
        return f.prefix + part;
    };

    for (std::size_t i = 0; i + 1 < toks.size(); ++i) {
        const Token& t = toks[i];
        switch (t.type) {
            case TokenType::LBrace:
            case TokenType::LBracket:
                stack.push_back({here(), t.type == TokenType::LBracket, 0, {}});
                break;
            case TokenType::RBrace:
            case TokenType::RBracket:
                stack.pop_back();
                break;
            case TokenType::String:
                if (toks[i + 1].type == TokenType::Colon) {
                    pending_key = t.value;
                    auto [it, inserted] = stack.back().seen.emplace(t.value, &t);
                    if (!inserted) {
                        std::string prefix = stack.back().prefix;
                        std::string part = key_component(t.value);
                        std::string path = prefix.empty() && part[0] == '[' ? "." + part : prefix + part;
                        out.push_back({t.value, path, t.line, t.column, it->second->line,
                                       it->second->column});
                    }
                    break;
                }
                here();
                break;
            case TokenType::Comma:
            case TokenType::Colon:
                break;
            default:
                here();
        }
    }
    return out;
}

}  // namespace jt
