#pragma once

#include <cctype>
#include <cstddef>
#include <optional>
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

// Returns the value at `path` (written exactly as flatten() prints paths,
// e.g. ".", ".a.b", ".a[0]", ".[\"odd key\"]") as compact JSON text, or
// std::nullopt when the document has no such value. Containers come back
// minified, so select(doc, ".") == minify(doc). If an object repeats a key,
// the last occurrence wins, as in most JSON parsers. Throws on invalid JSON.
inline std::optional<std::string> select(std::string_view src, std::string_view path) {
    validate(src);
    std::vector<Token> toks = tokenize(src);
    struct Frame {
        std::string prefix;
        bool is_array;
        std::size_t next_index = 0;
    };
    std::vector<Frame> stack;
    std::string pending_key;
    std::optional<std::string> found;

    auto here = [&]() -> std::string {
        if (stack.empty()) return ".";
        Frame& f = stack.back();
        std::string part = f.is_array ? "[" + std::to_string(f.next_index++) + "]"
                                      : key_component(pending_key);
        if (f.prefix.empty() && part[0] == '[') return "." + part;
        return f.prefix + part;
    };
    // Compact text of the value starting at toks[i]; leaves i on its last token.
    auto take = [&](std::size_t& i) {
        std::string out;
        int depth = 0;
        do {
            TokenType ty = toks[i].type;
            if (ty == TokenType::LBrace || ty == TokenType::LBracket) ++depth;
            if (ty == TokenType::RBrace || ty == TokenType::RBracket) --depth;
            out += token_text(toks[i]);
        } while (depth > 0 && ++i < toks.size());
        return out;
    };

    for (std::size_t i = 0; i + 1 < toks.size(); ++i) {
        const Token& t = toks[i];
        switch (t.type) {
            case TokenType::RBrace:
            case TokenType::RBracket:
                stack.pop_back();
                break;
            case TokenType::Comma:
            case TokenType::Colon:
                break;
            case TokenType::String:
                if (toks[i + 1].type == TokenType::Colon) {
                    pending_key = t.value;
                    break;
                }
                [[fallthrough]];
            default: {
                std::string p = here();
                bool container = t.type == TokenType::LBrace || t.type == TokenType::LBracket;
                if (p == path) {
                    // Copy the value, then rewind so its contents are still walked
                    // (a later duplicate key may hold a deeper match).
                    std::size_t j = i;
                    found = take(j);
                }
                if (container) {
                    // Root-level children are written ".a" / ".[0]", so keep the
                    // root prefix empty as flatten() does.
                    stack.push_back({p == "." ? "" : p, t.type == TokenType::LBracket});
                }
            }
        }
    }
    return found;
}

// Lists the keys of the object at `path` (same syntax as select()), decoded
// and in document order. A key repeated within the object is listed once,
// at its first position. Returns std::nullopt when there is no value at
// `path` or the value there is not an object. Throws on invalid JSON.
inline std::optional<std::vector<std::string>> keys(std::string_view src, std::string_view path) {
    std::optional<std::string> value = select(src, path);
    if (!value || value->empty() || (*value)[0] != '{') return std::nullopt;
    // `value` is compact, valid JSON, so a String followed by a Colon at
    // depth 1 is exactly a member name of the selected object.
    std::vector<Token> toks = tokenize(*value);
    std::vector<std::string> out;
    int depth = 0;
    for (std::size_t i = 0; i + 1 < toks.size(); ++i) {
        TokenType ty = toks[i].type;
        if (ty == TokenType::LBrace || ty == TokenType::LBracket) ++depth;
        else if (ty == TokenType::RBrace || ty == TokenType::RBracket) --depth;
        else if (depth == 1 && ty == TokenType::String && toks[i + 1].type == TokenType::Colon) {
            bool seen = false;
            for (const auto& k : out)
                if (k == toks[i].value) seen = true;
            if (!seen) out.push_back(toks[i].value);
        }
    }
    return out;
}

// Number of elements in the array at `path`, or of distinct member names in
// the object there (a repeated key counts once, matching keys()), using the
// same path syntax as select(). Returns std::nullopt when there is no value
// at `path` or it is a scalar. Throws on invalid JSON.
inline std::optional<std::size_t> length(std::string_view src, std::string_view path) {
    std::optional<std::string> value = select(src, path);
    if (!value || value->empty()) return std::nullopt;
    if ((*value)[0] == '{') return keys(*value, ".")->size();
    if ((*value)[0] != '[') return std::nullopt;
    // Compact, valid JSON: elements are separated by commas at depth 1.
    std::vector<Token> toks = tokenize(*value);
    if (toks.size() >= 2 && toks[1].type == TokenType::RBracket) return 0;  // "[]"
    std::size_t count = 1;
    int depth = 0;
    for (const Token& t : toks) {
        if (t.type == TokenType::LBrace || t.type == TokenType::LBracket) ++depth;
        else if (t.type == TokenType::RBrace || t.type == TokenType::RBracket) --depth;
        else if (t.type == TokenType::Comma && depth == 1) ++count;
    }
    return count;
}

// Elements of the array at `path` (same syntax as select()), each as
// compact JSON text, in order, so elements(doc, ".a")[i] == select(doc,
// ".a[i]"). Returns std::nullopt when there is no value at `path` or it is
// not an array. Throws on invalid JSON.
inline std::optional<std::vector<std::string>> elements(std::string_view src, std::string_view path) {
    std::optional<std::string> value = select(src, path);
    if (!value || value->empty() || (*value)[0] != '[') return std::nullopt;
    // Compact, valid JSON: elements are the token runs between the outer
    // brackets, separated by commas at depth 1.
    std::vector<Token> toks = tokenize(*value);
    std::vector<std::string> out;
    std::string cur;
    int depth = 0;
    for (const Token& t : toks) {
        if (t.type == TokenType::End) break;
        bool open = t.type == TokenType::LBrace || t.type == TokenType::LBracket;
        bool close = t.type == TokenType::RBrace || t.type == TokenType::RBracket;
        if (close) --depth;
        if (depth == 0) {                       // the outer '[' or ']'
            if (close && !cur.empty()) out.push_back(cur);
            if (open) ++depth;
            continue;
        }
        if (depth == 1 && t.type == TokenType::Comma) {
            out.push_back(cur);
            cur.clear();
            continue;
        }
        cur += token_text(t);
        if (open) ++depth;
    }
    return out;
}

// jq-style type name of the value at `path` (same syntax as select()):
// "object", "array", "string", "number", "boolean" or "null". Returns
// std::nullopt when there is no value at `path`. Throws on invalid JSON.
inline std::optional<std::string> type_of(std::string_view src, std::string_view path) {
    std::optional<std::string> value = select(src, path);
    if (!value || value->empty()) return std::nullopt;
    switch ((*value)[0]) {
        case '{': return std::string("object");
        case '[': return std::string("array");
        case '"': return std::string("string");
        case 't':
        case 'f': return std::string("boolean");
        case 'n': return std::string("null");
        default: return std::string("number");  // '-' or a digit
    }
}

}  // namespace jt
