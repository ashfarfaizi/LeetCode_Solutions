#include "json_comments.hpp"
#include "json_format.hpp"
#include "json_lint.hpp"
#include "json_paths.hpp"
#include "json_stats.hpp"
#include "json_tokenizer.hpp"
#include "json_validate.hpp"

#include <cstdio>
#include <functional>
#include <string>
#include <vector>

static int failures = 0;
static int passed = 0;

#define CHECK(cond)                                                     \
    do {                                                                \
        if (cond) {                                                     \
            ++passed;                                                   \
        } else {                                                        \
            ++failures;                                                 \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
        }                                                               \
    } while (0)

static bool fails(const std::string& src) {
    try {
        jt::tokenize(src);
    } catch (const jt::TokenizeError&) {
        return true;
    }
    return false;
}

static std::vector<jt::TokenType> types(const std::string& src) {
    std::vector<jt::TokenType> out;
    for (const auto& t : jt::tokenize(src)) out.push_back(t.type);
    return out;
}

static void test_punctuation_and_literals() {
    using T = jt::TokenType;
    CHECK((types("{ } [ ] : ,") ==
           std::vector<T>{T::LBrace, T::RBrace, T::LBracket, T::RBracket, T::Colon, T::Comma, T::End}));
    CHECK((types("[true,false,null]") ==
           std::vector<T>{T::LBracket, T::True, T::Comma, T::False, T::Comma, T::Null, T::RBracket, T::End}));
    CHECK((types(" \t\r\n") == std::vector<T>{T::End}));
    auto toks = jt::tokenize("  {\"a\": 1}");
    CHECK(toks[0].offset == 2);
    CHECK(toks[1].offset == 3);
    CHECK(toks[3].offset == 8);
    CHECK(fails("tru"));
    CHECK(fails("nulls"));
    CHECK(fails("@"));
}

static void test_strings() {
    auto toks = jt::tokenize(R"("hello" "a\"b\\c\/d" "\n\t\r\b\f" "")");
    CHECK(toks[0].value == "hello");
    CHECK(toks[1].value == "a\"b\\c/d");
    CHECK(toks[2].value == "\n\t\r\b\f");
    CHECK(toks[3].value.empty());
    CHECK(fails("\"abc"));
    CHECK(fails("\"bad \\q escape\""));
    CHECK(fails("\"tab\there\""));
    CHECK(fails("\"ends with backslash\\"));
}

static void test_unicode_escapes() {
    auto toks = jt::tokenize(R"("\u0041" "\u00e9" "\u20AC" "\ud83d\ude00" "a\u0000b")");
    CHECK(toks[0].value == "A");
    CHECK(toks[1].value == "\xC3\xA9");          // é
    CHECK(toks[2].value == "\xE2\x82\xAC");      // €
    CHECK(toks[3].value == "\xF0\x9F\x98\x80");  // U+1F600
    CHECK(toks[4].value == std::string("a\0b", 3));
    CHECK(fails(R"("\u12")"));
    CHECK(fails(R"("\u12G4")"));
    CHECK(fails(R"("\ud83d")"));         // high surrogate alone
    CHECK(fails(R"("\ud83d\u0041")"));   // high + non-low
    CHECK(fails(R"("\ude00")"));         // low surrogate alone
}

static void test_numbers() {
    for (const char* ok : {"0", "-0", "12", "-12", "3.25", "1e10", "1E+2", "-2.5e-3", "0.0"}) {
        auto toks = jt::tokenize(ok);
        CHECK(toks[0].type == jt::TokenType::Number && toks[0].value == ok);
    }
    auto toks = jt::tokenize("[1,-2]");
    CHECK(toks[1].value == "1" && toks[3].value == "-2");
    CHECK(fails("01"));
    CHECK(fails("-"));
    CHECK(fails("1."));
    CHECK(fails(".5"));
    CHECK(fails("1e"));
    CHECK(fails("+1"));
}

static void test_error_offsets() {
    try {
        jt::tokenize("[1, @]");
        CHECK(false);
    } catch (const jt::TokenizeError& e) {
        CHECK(e.offset() == 4);
        CHECK(e.line() == 1 && e.column() == 5);
    }
}

static void test_line_and_column() {
    auto toks = jt::tokenize("{\n  \"a\": [1,\r\n    2]\n}");
    CHECK(toks[0].line == 1 && toks[0].column == 1);  // {
    CHECK(toks[1].line == 2 && toks[1].column == 3);  // "a"
    CHECK(toks[3].line == 2 && toks[3].column == 8);  // [
    CHECK(toks[6].line == 3 && toks[6].column == 5);  // 2
    CHECK(toks[8].line == 4 && toks[8].column == 1);  // }
    CHECK(toks[9].type == jt::TokenType::End && toks[9].line == 4 && toks[9].column == 2);
    try {
        jt::tokenize("[\n  true,\n  nul ]");
        CHECK(false);
    } catch (const jt::TokenizeError& e) {
        CHECK(e.line() == 3 && e.column() == 3);
        CHECK(std::string(e.what()).find("line 3, column 3") != std::string::npos);
    }
}

static void test_validate() {
    for (const char* ok : {"1", "\"s\"", "null", " [ ] ", "{}", "[1, [2, [3]], {\"a\": {}}]",
                           "{\"k\": [true, false, null], \"n\": -1.5e3}"}) {
        std::string err;
        bool valid = jt::is_valid(ok, &err);
        CHECK(valid);
        if (!valid) std::printf("  %s -> %s\n", ok, err.c_str());
    }
    for (const char* bad : {"", "[", "]", "[1,]", "[,1]", "{\"a\"}", "{\"a\":}", "{1: 2}",
                            "{\"a\": 1,}", "[1 2]", "1 2", "[}", "{]", ":", "{\"a\" 1}"}) {
        CHECK(!jt::is_valid(bad));
    }
    try {
        jt::validate("{\n  \"a\": [1, 2,]\n}");
        CHECK(false);
    } catch (const jt::SyntaxError& e) {
        CHECK(e.line() == 2 && e.column() == 14);
        CHECK(std::string(e.what()).find("expected a value but found ']'") == 0);
    }
    // lexical errors still surface through validate
    std::string err;
    CHECK(!jt::is_valid("[01]", &err));
    CHECK(err.find("leading zeros") != std::string::npos);

    // deep nesting does not recurse, and max_depth is enforced
    std::string deep = std::string(100000, '[') + std::string(100000, ']');
    CHECK(jt::is_valid(deep));
    bool threw = false;
    try {
        jt::validate("[[[1]]]", 2);
    } catch (const jt::SyntaxError&) {
        threw = true;
    }
    CHECK(threw);
    jt::validate("[[1]]", 2);  // exactly at the limit is fine
}

static bool throws_on(std::string (*fn)(std::string_view), const std::string& src) {
    try {
        fn(src);
    } catch (const jt::TokenizeError&) {
        return true;
    }
    return false;
}

static void test_escape_and_minify() {
    CHECK(jt::escape_string("plain") == "\"plain\"");
    CHECK(jt::escape_string("a\"b\\c") == "\"a\\\"b\\\\c\"");
    CHECK(jt::escape_string("\n\t\r\b\f") == "\"\\n\\t\\r\\b\\f\"");
    CHECK(jt::escape_string(std::string("x\0\x1f", 3)) == "\"x\\u0000\\u001f\"");
    CHECK(jt::escape_string("\xC3\xA9") == "\"\xC3\xA9\"");  // UTF-8 kept as is
    CHECK(jt::escape_string("a/b") == "\"a/b\"");

    CHECK(jt::minify(" { \"a\" : [ 1 , 2.50 ,\n true ] ,\t\"b\" : null } ") ==
          "{\"a\":[1,2.50,true],\"b\":null}");
    CHECK(jt::minify("\"\\u0041\\/\"") == "\"A/\"");  // escapes normalised
    CHECK(jt::minify("[ ]") == "[]");
    CHECK(jt::minify("-1e+5") == "-1e+5");
    std::string doc = R"({"k": ["x\ny", {"z": false}], "e": {}})";
    CHECK(jt::minify(jt::minify(doc)) == jt::minify(doc));  // idempotent
    CHECK(jt::is_valid(jt::minify(doc)));
    CHECK(throws_on(jt::minify, "[1,]"));
    CHECK(throws_on(jt::minify, "{\"a\": tru}"));
}

static std::string pretty4(std::string_view src) { return jt::pretty(src, 4); }

static void test_pretty() {
    CHECK(jt::pretty("1") == "1");
    CHECK(jt::pretty(" [ ] ") == "[]");
    CHECK(jt::pretty("{ }") == "{}");
    CHECK(jt::pretty("[1,2]") == "[\n  1,\n  2\n]");
    CHECK(jt::pretty(R"({"a":[1,{}],"b":{"c":"x\ty"}})") ==
          "{\n"
          "  \"a\": [\n"
          "    1,\n"
          "    {}\n"
          "  ],\n"
          "  \"b\": {\n"
          "    \"c\": \"x\\ty\"\n"
          "  }\n"
          "}");
    CHECK(pretty4("[[true]]") == "[\n    [\n        true\n    ]\n]");
    CHECK(jt::pretty("[null,[]]", 0) == "[\nnull,\n[]\n]");
    // pretty output round-trips through minify
    std::string doc = R"({"k":[1.50,"\u00e9",[[]],{"z":false}],"e":{}})";
    CHECK(jt::minify(jt::pretty(doc)) == jt::minify(doc));
    CHECK(throws_on(pretty4, "[1 2]"));
}

static void test_stats() {
    jt::Stats s = jt::stats(R"({"a": [1, 2.5, "x"], "b": {"c": null, "d": [true, false, []]}, "e": "y"})");
    CHECK(s.objects == 2);
    CHECK(s.arrays == 3);
    CHECK(s.keys == 5);
    CHECK(s.strings == 2);
    CHECK(s.numbers == 2);
    CHECK(s.booleans == 2);
    CHECK(s.nulls == 1);
    CHECK(s.max_depth == 4);

    jt::Stats scalar = jt::stats("\"just a string\"");
    CHECK(scalar.strings == 1 && scalar.keys == 0 && scalar.max_depth == 0);
    CHECK(jt::stats("[[[]]]").max_depth == 3);
    CHECK(jt::stats("[\"k\", \"v\"]").keys == 0);  // strings in arrays are values
    bool threw = false;
    try {
        jt::stats("{\"a\" 1}");
    } catch (const jt::SyntaxError&) {
        threw = true;
    }
    CHECK(threw);
}

static void test_strip_comments() {
    std::string src = "{\n  // name\n  \"a\": 1, /* inline */ \"b\": [2 /* x\n y */, 3]\n}";
    std::string out = jt::strip_comments(src);
    CHECK(out.size() == src.size());
    CHECK(jt::minify(out) == "{\"a\":1,\"b\":[2,3]}");
    auto toks = jt::tokenize(out);
    CHECK(toks[1].line == 3 && toks[1].column == 3);  // "a" keeps its position
    CHECK(toks[10].type == jt::TokenType::Number && toks[10].line == 4);  // 3 after the multi-line comment

    // markers inside strings are not comments, including after an escaped quote
    CHECK(jt::strip_comments(R"(["http://x", "/*no*/", "q\"//"])") == R"(["http://x", "/*no*/", "q\"//"])");
    CHECK(jt::strip_comments("1 // trailing") == "1            ");
    CHECK(jt::strip_comments("[1, 2 / 3]") == "[1, 2 / 3]");  // lone slash stays and fails later
    CHECK(!jt::is_valid(jt::strip_comments("[1, 2 / 3]")));
    try {
        jt::strip_comments("[1,\n  /* open");
        CHECK(false);
    } catch (const jt::TokenizeError& e) {
        CHECK(e.offset() == 6 && e.line() == 2 && e.column() == 3);
    }
}

static std::string flat(const std::string& src) {
    std::string s;
    for (const auto& e : jt::flatten(src)) s += e.path + "=" + e.value + ";";
    return s;
}

static void test_flatten() {
    CHECK(flat(R"({"a": {"b": [1, "x", null]}, "c": true})") ==
          R"(.a.b[0]=1;.a.b[1]="x";.a.b[2]=null;.c=true;)");
    CHECK(flat("42") == ".=42;");
    CHECK(flat("[]") == ".=[];");
    CHECK(flat(R"({"e": {}, "f": [[], {}]})") == ".e={};.f[0]=[];.f[1]={};");
    // Keys that are not plain identifiers are quoted and escaped.
    CHECK(flat(R"({"my key": 1, "1st": 2, "q\"": 3, "_ok9": 4})") ==
          R"(.["my key"]=1;.["1st"]=2;.["q\""]=3;._ok9=4;)");
    CHECK(flat(R"([{"a": 1}, {"a": 2}])") == ".[0].a=1;.[1].a=2;");
    CHECK(jt::key_component("") == "[\"\"]");
    bool threw = false;
    try {
        jt::flatten("[1,]");
    } catch (const jt::TokenizeError&) {
        threw = true;
    }
    CHECK(threw);
}

static std::string dups(const std::string& src) {
    std::string s;
    for (const auto& d : jt::find_duplicate_keys(src))
        s += d.path + "@" + std::to_string(d.line) + ":" + std::to_string(d.column) + "<" +
             std::to_string(d.first_line) + ":" + std::to_string(d.first_column) + ";";
    return s;
}

static void test_duplicate_keys() {
    CHECK(dups(R"({"a": 1, "b": 2})").empty());
    CHECK(dups("[1, 2, 1]").empty());
    CHECK(dups(R"({"a": 1, "a": 2})") == ".a@1:10<1:2;");
    // The same key in different objects is fine; nesting is tracked per object.
    CHECK(dups(R"({"x": {"a": 1}, "y": {"a": 2}})").empty());
    CHECK(dups("{\"o\": [{\"k\": 1,\n \"k\": 2}]}") == ".o[0].k@2:2<1:9;");
    // Keys are compared after decoding escapes.
    CHECK(dups(R"({"a": 1, "a": 2})") == ".a@1:10<1:2;");
    // Every extra occurrence is reported against the first one.
    CHECK(dups(R"({"my key": 1, "my key": 2, "my key": 3})") ==
          R"(.["my key"]@1:15<1:2;.["my key"]@1:28<1:2;)");
    // A key whose value is a container still counts as a member.
    CHECK(dups(R"({"a": {}, "a": []})") == ".a@1:11<1:2;");
    bool threw = false;
    try {
        jt::find_duplicate_keys(R"({"a": 1,})");
    } catch (const jt::TokenizeError&) {
        threw = true;
    }
    CHECK(threw);
}

static std::string sel(const std::string& src, const std::string& path) {
    auto v = jt::select(src, path);
    return v ? *v : "<none>";
}

static void test_select() {
    const std::string doc = R"({"a": {"b": [10, {"c": "x y"}, []]}, "my key": null, "n": 1.5e3})";
    CHECK(sel(doc, ".") == jt::minify(doc));
    CHECK(sel(doc, ".a.b[0]") == "10");
    CHECK(sel(doc, ".a.b[1]") == R"({"c":"x y"})");
    CHECK(sel(doc, ".a.b[1].c") == R"("x y")");
    CHECK(sel(doc, ".a.b[2]") == "[]");
    CHECK(sel(doc, R"(.["my key"])") == "null");
    CHECK(sel(doc, ".n") == "1.5e3");
    CHECK(sel(doc, ".a.b[3]") == "<none>");
    CHECK(sel(doc, ".missing") == "<none>");
    CHECK(sel(doc, "a") == "<none>");
    CHECK(sel("[[1, 2], 3]", ".[0][1]") == "2");
    CHECK(sel("[[1, 2], 3]", ".[1]") == "3");
    CHECK(sel("42", ".") == "42");
    // Every path that flatten() prints can be selected back.
    for (const auto& e : jt::flatten(doc)) CHECK(sel(doc, e.path) == e.value);
    // With a repeated key the last occurrence wins.
    CHECK(sel(R"({"k": {"x": 1}, "k": {"x": 2}})", ".k.x") == "2");
    bool threw = false;
    try {
        jt::select("[1 2]", ".");
    } catch (const jt::TokenizeError&) {
        threw = true;
    }
    CHECK(threw);
}

static std::string ks(const std::string& src, const std::string& path) {
    auto v = jt::keys(src, path);
    if (!v) return "<none>";
    std::string out;
    for (const auto& k : *v) out += k + "|";
    return out;
}

static void test_keys() {
    const std::string doc = R"({"b": 1, "a": {"x": [], "y\u0041": {"z": 0}}, "c": [{"k": 1}]})";
    CHECK(ks(doc, ".") == "b|a|c|");
    CHECK(ks(doc, ".a") == "x|yA|");          // escapes are decoded
    CHECK(ks(doc, ".a.yA") == "z|");
    CHECK(ks(doc, ".c[0]") == "k|");
    CHECK(ks(doc, ".c") == "<none>");          // an array, not an object
    CHECK(ks(doc, ".b") == "<none>");          // a scalar
    CHECK(ks(doc, ".missing") == "<none>");
    CHECK(ks("{}", ".") == "");
    CHECK(ks(R"({"k": 1, "j": 2, "k": 3})", ".") == "k|j|");  // duplicates once
    bool threw = false;
    try {
        jt::keys("{\"a\" 1}", ".");
    } catch (const jt::TokenizeError&) {
        threw = true;
    }
    CHECK(threw);
}

static std::string els(const std::string& src, const std::string& path) {
    auto v = jt::elements(src, path);
    if (!v) return "<none>";
    std::string out;
    for (const auto& e : *v) out += e + "|";
    return out;
}

static void test_elements() {
    const std::string doc = R"({"a": [1, [2, 3], {"x": "y,z"}, "s\u0041", null], "b": [], "c": {"d": [[]]}, "e": 7})";
    CHECK(els(doc, ".a") == "1|[2,3]|{\"x\":\"y,z\"}|\"sA\"|null|");
    CHECK(els(doc, ".a[1]") == "2|3|");
    CHECK(els(doc, ".b") == "");
    CHECK(els(doc, ".c.d") == "[]|");
    CHECK(els(doc, ".c.d[0]") == "");
    CHECK(els(doc, ".c") == "<none>");         // an object, not an array
    CHECK(els(doc, ".e") == "<none>");         // a scalar
    CHECK(els(doc, ".missing") == "<none>");
    CHECK(els("[ true , -1.5e3 ]", ".") == "true|-1.5e3|");
    auto v = jt::elements(doc, ".a");
    for (std::size_t i = 0; v && i < v->size(); ++i)
        CHECK((*v)[i] == jt::select(doc, ".a[" + std::to_string(i) + "]").value());
    CHECK(v && v->size() == jt::length(doc, ".a").value());
    bool threw = false;
    try {
        jt::elements("[1,]", ".");
    } catch (const jt::TokenizeError&) {
        threw = true;
    }
    CHECK(threw);
}

static long len(const std::string& src, const std::string& path) {
    auto n = jt::length(src, path);
    return n ? static_cast<long>(*n) : -1;
}

static void test_length() {
    const std::string doc = R"({"a": [1, [2, 3], {"x": 1, "y": 2}, "s,t"], "b": {}, "c": [], "d": 7})";
    CHECK(len(doc, ".") == 4);
    CHECK(len(doc, ".a") == 4);              // nested commas don't count
    CHECK(len(doc, ".a[1]") == 2);
    CHECK(len(doc, ".a[2]") == 2);
    CHECK(len(doc, ".b") == 0);
    CHECK(len(doc, ".c") == 0);
    CHECK(len(doc, ".d") == -1);             // scalar
    CHECK(len(doc, ".a[3]") == -1);          // a string, even with a comma in it
    CHECK(len(doc, ".missing") == -1);
    CHECK(len("[[]]", ".") == 1);
    CHECK(len(R"({"k": 1, "j": 2, "k": 3})", ".") == 2);  // duplicates once
    bool threw = false;
    try {
        jt::length("[1 2]", ".");
    } catch (const jt::TokenizeError&) {
        threw = true;
    }
    CHECK(threw);
}

static std::string type_at(const std::string& src, const std::string& path) {
    auto t = jt::type_of(src, path);
    return t ? *t : "<none>";
}

static void test_type_of() {
    const std::string doc =
        R"({"o": {"k": 1}, "a": [true, false, null], "s": "x", "n": -1.5e3, "z": 0, "e": {}})";
    CHECK(type_at(doc, ".") == "object");
    CHECK(type_at(doc, ".o") == "object");
    CHECK(type_at(doc, ".e") == "object");
    CHECK(type_at(doc, ".a") == "array");
    CHECK(type_at(doc, ".a[0]") == "boolean");
    CHECK(type_at(doc, ".a[1]") == "boolean");
    CHECK(type_at(doc, ".a[2]") == "null");
    CHECK(type_at(doc, ".s") == "string");
    CHECK(type_at(doc, ".n") == "number");
    CHECK(type_at(doc, ".z") == "number");
    CHECK(type_at(doc, ".o.k") == "number");
    CHECK(type_at(doc, ".missing") == "<none>");
    CHECK(type_at(doc, ".a[3]") == "<none>");
    CHECK(type_at("\"top\"", ".") == "string");
    bool threw = false;
    try {
        jt::type_of("{\"a\" 1}", ".");
    } catch (const jt::TokenizeError&) {
        threw = true;
    }
    CHECK(threw);
}

static void test_sort_keys() {
    CHECK(jt::sort_keys("1") == "1");
    CHECK(jt::sort_keys(" { } ") == "{}");
    CHECK(jt::sort_keys("[ ]") == "[]");
    CHECK(jt::sort_keys(R"({"b": 1, "a": 2, "c": 3})") == R"({"a":2,"b":1,"c":3})");
    // Nested objects are sorted too, arrays keep their order.
    CHECK(jt::sort_keys(R"({"z": [3, {"y": 1, "x": 2}, 1], "m": {"q": {}, "p": []}})") ==
          R"({"m":{"p":[],"q":{}},"z":[3,{"x":2,"y":1},1]})");
    // Keys compare after decoding escapes; repeats stay in document order.
    CHECK(jt::sort_keys(R"({"\u0062": 1, "a": 2, "b": 3})") == R"({"a":2,"b":1,"b":3})");
    CHECK(jt::sort_keys(R"({"B": 1, "a": 2, "_": 3})") == R"({"B":1,"_":3,"a":2})");  // byte order
    std::string doc = R"({"k": ["x\ny", {"z": false, "a": -1.50}], "e": {}})";
    CHECK(jt::sort_keys(jt::sort_keys(doc)) == jt::sort_keys(doc));  // idempotent
    CHECK(jt::is_valid(jt::sort_keys(doc)));
    CHECK(jt::sort_keys(doc).size() == jt::minify(doc).size());       // only reordered
    CHECK(jt::pretty(jt::sort_keys(R"({"b":1,"a":[]})")) == "{\n  \"a\": [],\n  \"b\": 1\n}");
    CHECK(throws_on(jt::sort_keys, "{\"a\": 1,}"));
    CHECK(throws_on(jt::sort_keys, "[1 2]"));
}

int main() {
    test_punctuation_and_literals();
    test_strings();
    test_unicode_escapes();
    test_numbers();
    test_error_offsets();
    test_line_and_column();
    test_validate();
    test_escape_and_minify();
    test_pretty();
    test_stats();
    test_strip_comments();
    test_flatten();
    test_duplicate_keys();
    test_select();
    test_keys();
    test_length();
    test_elements();
    test_type_of();
    test_sort_keys();
    std::printf("%d passed, %d failed\n", passed, failures);
    return failures == 0 ? 0 : 1;
}
