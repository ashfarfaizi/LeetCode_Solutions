// Minimal self-contained test runner: no external framework needed.
#include <cmath>
#include <iostream>
#include <string>

#include "evaluator.hpp"
#include "lexer.hpp"
#include "parser.hpp"

using namespace expr;

static int failures = 0, checks = 0;

#define CHECK(cond)                                                          \
    do {                                                                     \
        ++checks;                                                            \
        if (!(cond)) {                                                       \
            ++failures;                                                      \
            std::cerr << __FILE__ << ":" << __LINE__ << ": FAILED " #cond "\n"; \
        }                                                                    \
    } while (0)

template <typename F>
static bool throwsParseError(F f) {
    try {
        f();
    } catch (const ParseError&) {
        return true;
    }
    return false;
}

static void testLexer() {
    auto t = tokenize("3 + 4.5*(2-1)");
    CHECK(t.size() == 9);
    CHECK(t[0] == (Token{TokenType::Number, 3.0, '\0'}));
    CHECK(t[1] == (Token{TokenType::Operator, 0.0, '+'}));
    CHECK(t[2] == (Token{TokenType::Number, 4.5, '\0'}));
    CHECK(t[4].type == TokenType::LParen);
    CHECK(t[8].type == TokenType::RParen);

    CHECK(tokenize("").empty());
    CHECK(tokenize("   \t ").empty());
    CHECK(tokenize(".25")[0].value == 0.25);
    CHECK(tokenize("2^3")[1].op == '^');
    CHECK(tokenize("7%3")[1].op == '%');

    auto id = tokenize("2*pi_2 + x1");
    CHECK(id.size() == 5);
    CHECK(id[2] == (Token{TokenType::Identifier, 0.0, '\0', "pi_2"}));
    CHECK(id[4].name == "x1");

    CHECK(tokenize("x = 1")[1].type == TokenType::Assign);

    CHECK(tokenize("1e3")[0].value == 1000.0);
    CHECK(tokenize("2.5E-2")[0].value == 0.025);
    CHECK(tokenize(".5e+1")[0].value == 5.0);
    CHECK(tokenize("1e3").size() == 1);
    // Hex and binary integer literals.
    CHECK(tokenize("0xff")[0].value == 255.0);
    CHECK(tokenize("0X1A")[0].value == 26.0);
    CHECK(tokenize("0b1011")[0].value == 11.0);
    CHECK(tokenize("0xFF+0b1").size() == 3);
    CHECK(throwsParseError([] { tokenize("0b102"); }));
    CHECK(throwsParseError([] { tokenize("0x1g"); }));
    CHECK(throwsParseError([] { tokenize("0x1.5"); }));
    // A bare prefix with no digits is just 0 followed by an identifier.
    auto bare = tokenize("0b");
    CHECK(bare.size() == 2 && bare[0].value == 0.0 && bare[1].name == "b");
    // A dangling exponent is not part of the number: "2e" is 2 then e.
    auto noExp = tokenize("2e");
    CHECK(noExp.size() == 2);
    CHECK(noExp[1].name == "e");
    CHECK(tokenize("3e-x").size() == 4);

    auto cmp = tokenize("a<=b>=c==d!=e<f>g");
    CHECK(cmp.size() == 13);
    CHECK(cmp[1].op == 'l');
    CHECK(cmp[3].op == 'g');
    CHECK(cmp[5].op == 'E');
    CHECK(cmp[7].op == 'N');
    CHECK(cmp[9].op == '<');
    CHECK(cmp[11].op == '>');
    CHECK(tokenize("x = 1")[1].type == TokenType::Assign);
    CHECK(tokenize("3!")[1].op == '!');
    CHECK(tokenize("3!=3")[1].op == 'N');

    CHECK(throwsParseError([] { tokenize("1 $ 2"); }));
    CHECK(throwsParseError([] { tokenize("1.2.3"); }));
    CHECK(throwsParseError([] { tokenize("."); }));
}

// Render RPN tokens as a compact string, e.g. "3 4 2 * +".
static std::string rpnString(const std::string& src) {
    std::string out;
    for (const Token& t : toRPN(tokenize(src))) {
        if (!out.empty()) out += ' ';
        if (t.type == TokenType::Identifier || t.type == TokenType::Function) {
            out += t.name;
        } else if (t.type == TokenType::Number) {
            double v = t.value;
            out += (v == std::floor(v)) ? std::to_string(static_cast<long long>(v)) : std::to_string(v);
        } else {
            out += t.op;
        }
    }
    return out;
}

static void testParser() {
    CHECK(rpnString("3 + 4 * 2") == "3 4 2 * +");
    CHECK(rpnString("(3 + 4) * 2") == "3 4 + 2 *");
    CHECK(rpnString("10 - 4 - 3") == "10 4 - 3 -");      // left-assoc
    CHECK(rpnString("2 ^ 3 ^ 2") == "2 3 2 ^ ^");        // right-assoc
    CHECK(rpnString("8 / 2 * 3") == "8 2 / 3 *");
    CHECK(rpnString("1 + 7 % 4") == "1 7 4 % +");
    CHECK(rpnString("((1))") == "1");
    CHECK(rpnString("") == "");

    CHECK(rpnString("-3 + 4") == "3 u 4 +");
    CHECK(rpnString("-2 ^ 2") == "2 2 ^ u");
    CHECK(rpnString("2 ^ -1") == "2 1 u ^");
    CHECK(rpnString("+5") == "5");
    CHECK(rpnString("2 * pi") == "2 pi *");
    CHECK(rpnString("sqrt(x + 1)") == "x 1 + sqrt");
    CHECK(rpnString("-abs(2) ^ 2") == "2 abs 2 ^ u");
    CHECK(rpnString("sin(cos(0))") == "0 cos sin");
    CHECK(rpnString("max(1, 2 + 3)") == "1 2 3 + max");
    CHECK(rpnString("min(a, max(b, c), d)") == "a b c max d min");
    CHECK(toRPN(tokenize("max(1, 2, 3)")).back().value == 3);
    auto show = [](const std::string& src) { return rpnToString(toRPN(tokenize(src))); };
    CHECK(show("a || b && c < 1") == "a b c 1 < && ||");
    CHECK(throwsParseError([] { tokenize("1 & 2"); }));
    CHECK(throwsParseError([] { tokenize("1 | 2"); }));
    CHECK(show("-max(1, 2.5) * x") == "1 2.5 max/2 neg x *");
    CHECK(show("sqrt(0.125) % 3") == "0.125 sqrt 3 %");
    CHECK(show("") == "");
    CHECK(show("1 + 2 <= 3 * 4") == "1 2 + 3 4 * <=");
    CHECK(show("a == b != c") == "a b == c !=");
    CHECK(show("2 ^ 3!") == "2 3 ! ^");
    CHECK(show("-n! + 1") == "n ! neg 1 +");
    CHECK(show("(1 + 2)!!") == "1 2 + ! !");
    CHECK(throwsParseError([] { toRPN(tokenize("!3")); }));
    CHECK(throwsParseError([] { toRPN(tokenize("2 * !")); }));
    CHECK(throwsParseError([] { toRPN(tokenize("sqrt(4")); }));
    CHECK(throwsParseError([] { toRPN(tokenize("1, 2")); }));
    CHECK(throwsParseError([] { toRPN(tokenize("1 + x = 2")); }));
    CHECK(throwsParseError([] { toRPN(tokenize("(1, 2)")); }));

    CHECK(throwsParseError([] { toRPN(tokenize("(1 + 2")); }));
    CHECK(throwsParseError([] { toRPN(tokenize("* 3")); }));
    CHECK(throwsParseError([] { toRPN(tokenize("2 * / 3")); }));
    CHECK(throwsParseError([] { toRPN(tokenize("1 + 2)")); }));
}

static bool near(double a, double b) { return std::fabs(a - b) < 1e-9; }

template <typename F>
static bool throwsEvalError(F f) {
    try {
        f();
    } catch (const EvalError&) {
        return true;
    }
    return false;
}

static void testEvaluator() {
    CHECK(near(evaluate("3 + 4 * 2"), 11));
    CHECK(near(evaluate("(3 + 4) * 2"), 14));
    CHECK(near(evaluate("10 - 4 - 3"), 3));
    CHECK(near(evaluate("2 ^ 3 ^ 2"), 512));
    CHECK(near(evaluate("7 / 2"), 3.5));
    CHECK(near(evaluate("1.5 * (2 + 0.5)"), 3.75));
    CHECK(near(evaluate("42"), 42));
    CHECK(near(evaluate("(3 + 4) * 2 ^ 2"), 28));  // README example

    CHECK(near(evaluate("-3 + 4"), 1));
    CHECK(near(evaluate("-2 ^ 2"), -4));
    CHECK(near(evaluate("2 ^ -1"), 0.5));
    CHECK(near(evaluate("--5"), 5));
    CHECK(near(evaluate("3 * -(2 + 1)"), -9));
    CHECK(near(evaluate("-3 * 2"), -6));

    CHECK(near(evaluate("7 % 3"), 1));
    CHECK(near(evaluate("-7 % 3"), -1));
    CHECK(near(evaluate("5.5 % 2"), 1.5));
    CHECK(near(evaluate("2 * 7 % 4"), 2));  // left-assoc with *

    CHECK(near(evaluate("pi"), 3.14159265358979323846));
    CHECK(near(evaluate("2 * pi"), 6.28318530717958647692));
    CHECK(near(evaluate("e ^ 2"), 7.38905609893064951));

    CHECK(throwsEvalError([] { evaluate("1 / 0"); }));
    CHECK(near(evaluate("sqrt(16) + 1"), 5));
    CHECK(near(evaluate("abs(-3.5)"), 3.5));
    CHECK(near(evaluate("ln(e ^ 3)"), 3));
    CHECK(near(evaluate("log10(1000)"), 3));
    CHECK(near(evaluate("log2(1024)"), 10));
    CHECK(near(evaluate("log2(0.125)"), -3));
    CHECK(near(evaluate("log2(10) - log(10, 2)"), 0));
    CHECK(throwsEvalError([] { evaluate("log2(0)"); }));
    CHECK(near(evaluate("sin(pi / 2) + cos(0)"), 2));
    CHECK(near(evaluate("floor(2.7) + ceil(2.1) + round(2.5)"), 8));
    CHECK(near(evaluate("2 * sqrt(sqrt(16))"), 4));

    CHECK(throwsEvalError([] { evaluate("foo + 1"); }));
    CHECK(throwsEvalError([] { evaluate("foo(1)"); }));
    CHECK(throwsEvalError([] { evaluate("sqrt(-1)"); }));
    CHECK(throwsEvalError([] { evaluate("ln(0)"); }));
    CHECK(throwsEvalError([] { evaluate("sqrt()"); }));

    CHECK(near(evaluate("max(3, 9, 4)"), 9));
    CHECK(near(evaluate("min(3, -9, 4) * 2"), -18));
    CHECK(near(evaluate("max(7)"), 7));
    CHECK(near(evaluate("sum(1, 2, 3, 4)"), 10));
    CHECK(near(evaluate("sum(-2.5)"), -2.5));
    CHECK(near(evaluate("avg(1, 2, 6)"), 3));
    CHECK(near(evaluate("avg(2, sum(1, 1)) * 2"), 4));
    CHECK(throwsEvalError([] { evaluate("sum()"); }));
    CHECK(throwsEvalError([] { evaluate("avg()"); }));
    CHECK(near(evaluate("prod(2, 3, 4)"), 24));
    CHECK(near(evaluate("prod(-1.5)"), -1.5));
    CHECK(near(evaluate("prod(1, 2, 3, 4, 5)"), evaluate("5!")));
    CHECK(near(evaluate("prod(7, 0, 9)"), 0));
    CHECK(throwsEvalError([] { evaluate("prod()"); }));
    CHECK(throwsEvalError([] { evaluate("prod(1e200, 1e200)"); }));
    CHECK(near(evaluate("gmean(2, 8)"), 4));
    CHECK(near(evaluate("gmean(1, 3, 9)"), 3));
    CHECK(near(evaluate("gmean(1e200, 1e200)") / 1e200, 1));  // no overflow via logs
    CHECK(near(evaluate("hmean(1, 4, 4)"), 2));
    CHECK(near(evaluate("hmean(40, 60)"), 48));
    CHECK(evaluate("hmean(2, 9)") <= evaluate("gmean(2, 9)"));
    CHECK(evaluate("gmean(2, 9)") <= evaluate("avg(2, 9)"));
    CHECK(throwsEvalError([] { evaluate("gmean()"); }));
    CHECK(throwsEvalError([] { evaluate("gmean(4, -1)"); }));
    CHECK(throwsEvalError([] { evaluate("hmean(3, 0)"); }));
    CHECK(near(evaluate("rms(3, 4, 5, 0)"), std::sqrt(12.5)));
    CHECK(near(evaluate("rms(-2, 2)"), 2));
    CHECK(near(evaluate("rms(0, 0)"), 0));
    CHECK(near(evaluate("rms(1e200, 1e200)") / 1e200, 1));  // no overflow when squaring
    CHECK(evaluate("rms(1, 7)") >= evaluate("avg(1, 7)"));
    CHECK(throwsEvalError([] { evaluate("rms()"); }));
    CHECK(near(evaluate("range(4, -1, 9, 2)"), 10));
    CHECK(near(evaluate("range(3)"), 0));
    CHECK(near(evaluate("range(1, 2) * 5"), 5));
    CHECK(throwsEvalError([] { evaluate("range()"); }));
    CHECK(near(evaluate("mad(2, 4, 6, 8)"), 2));
    CHECK(near(evaluate("mad(5)"), 0));
    CHECK(near(evaluate("mad(-3, 3)"), 3));
    CHECK(evaluate("mad(1, 2, 3, 100)") <= evaluate("stddev(1, 2, 3, 100)"));
    CHECK(throwsEvalError([] { evaluate("mad()"); }));
    CHECK(near(evaluate("median(5, 1, 3)"), 3));
    CHECK(near(evaluate("median(4, 1, 3, 2)"), 2.5));
    CHECK(near(evaluate("median(-7)"), -7));
    CHECK(near(evaluate("median(1, 100, 2) + avg(1, 100, 2)"), 36.333333333333336));
    CHECK(throwsEvalError([] { evaluate("median()"); }));
    CHECK(near(evaluate("percentile(50, 4, 1, 3, 2)"), evaluate("median(4, 1, 3, 2)")));
    CHECK(near(evaluate("percentile(0, 7, -2, 5)"), -2));
    CHECK(near(evaluate("percentile(100, 7, -2, 5)"), 7));
    CHECK(near(evaluate("percentile(25, 1, 2, 3, 4)"), 1.75));
    CHECK(near(evaluate("percentile(90, 10, 20, 30, 40, 50)"), 46));
    CHECK(near(evaluate("percentile(33, 8)"), 8));
    CHECK(throwsEvalError([] { evaluate("percentile(50)"); }));
    CHECK(throwsEvalError([] { evaluate("percentile(101, 1, 2)"); }));
    CHECK(throwsEvalError([] { evaluate("percentile(-1, 1, 2)"); }));
    CHECK(near(evaluate("hypot(3, 4)"), 5));
    CHECK(near(evaluate("log(8, 2)"), 3));
    CHECK(near(evaluate("log(1000, 10)"), 3));
    CHECK(near(evaluate("log(e ^ 2, e)"), 2));
    CHECK(near(evaluate("log(0.25, 2)"), -2));
    CHECK(throwsEvalError([] { evaluate("log(0, 2)"); }));
    CHECK(throwsEvalError([] { evaluate("log(5, 1)"); }));
    CHECK(throwsEvalError([] { evaluate("log(5, -2)"); }));
    CHECK(throwsEvalError([] { evaluate("log(5)"); }));
    CHECK(near(evaluate("1.5e3 / 3"), 500));
    CHECK(near(evaluate("2e-1 * 10"), 2));
    CHECK(near(evaluate("1 < 2"), 1));
    CHECK(near(evaluate("2 < 1"), 0));
    CHECK(near(evaluate("2 <= 2") + evaluate("3 >= 4"), 1));
    CHECK(near(evaluate("1 + 1 == 2"), 1));
    CHECK(near(evaluate("2 ^ 3 != 8"), 0));
    CHECK(near(evaluate("(3 > 2) * 10"), 10));
    CHECK(near(evaluate("-1 < 0"), 1));
    CHECK(near(evaluate("1 && 2"), 1));
    CHECK(near(evaluate("1 && 0"), 0));
    CHECK(near(evaluate("0 || -3"), 1));
    CHECK(near(evaluate("0 || 0"), 0));
    CHECK(near(evaluate("3 > 2 && 2 > 1"), 1));
    CHECK(near(evaluate("1 || 0 && 0"), 1));    // && binds tighter than ||
    CHECK(near(evaluate("(1 || 0) && 0"), 0));
    CHECK(throwsEvalError([] { evaluate("0 && 1 / 0"); }));  // no short-circuit
    CHECK(near(evaluate("if(1, 10, 20)"), 10));
    CHECK(near(evaluate("if(0, 10, 20)"), 20));
    CHECK(near(evaluate("if(2 > 3, 1, if(2 == 2, 7, 8))"), 7));
    CHECK(near(evaluate("not(0) + not(5)"), 1));
    CHECK(near(evaluate("not(1 && 0)"), 1));
    CHECK(throwsEvalError([] { evaluate("if(1, 2)"); }));
    CHECK(throwsEvalError([] { evaluate("not(1, 2)"); }));
    CHECK(near(evaluate("clamp(5, 0, 10)"), 5));
    CHECK(near(evaluate("clamp(-3, 0, 10)"), 0));
    CHECK(near(evaluate("clamp(42, 0, 10)"), 10));
    CHECK(near(evaluate("clamp(2.5, 2.5, 2.5)"), 2.5));
    CHECK(throwsEvalError([] { evaluate("clamp(1, 10, 0)"); }));
    CHECK(throwsEvalError([] { evaluate("clamp(1, 2)"); }));
    CHECK(near(evaluate("lerp(10, 20, 0.25)"), 12.5));
    CHECK(near(evaluate("lerp(10, 20, 0)"), 10));
    CHECK(near(evaluate("lerp(10, 20, 1)"), 20));
    CHECK(near(evaluate("lerp(0, 10, 1.5)"), 15));   // extrapolates
    CHECK(near(evaluate("lerp(5, -5, 0.5)"), 0));
    CHECK(near(evaluate("invlerp(10, 20, 12.5)"), 0.25));
    CHECK(near(evaluate("invlerp(20, 10, 12.5)"), 0.75));
    CHECK(near(evaluate("invlerp(0, 10, lerp(0, 10, 0.3))"), 0.3));
    CHECK(throwsEvalError([] { evaluate("invlerp(3, 3, 1)"); }));
    CHECK(throwsEvalError([] { evaluate("lerp(1, 2)"); }));
    CHECK(near(evaluate("5!"), 120));
    CHECK(near(evaluate("0!"), 1));
    CHECK(near(evaluate("2 ^ 3!"), 64));
    CHECK(near(evaluate("-3!"), -6));
    CHECK(near(evaluate("3!!"), 720));
    CHECK(near(evaluate("4! / 2!"), 12));
    CHECK(near(evaluate("3! != 6"), 0));
    CHECK(throwsEvalError([] { evaluate("(-1)!"); }));
    CHECK(throwsEvalError([] { evaluate("2.5!"); }));
    CHECK(throwsEvalError([] { evaluate("171!"); }));
    CHECK(near(evaluate("cbrt(-27)"), -3));
    CHECK(near(evaluate("sign(-4) + sign(0) + sign(9)"), 0));
    CHECK(near(evaluate("trunc(-2.7)"), -2));
    CHECK(near(evaluate("gcd(48, 18)"), 6));
    CHECK(near(evaluate("gcd(-12, 0)"), 12));
    CHECK(near(evaluate("lcm(4, 6)"), 12));
    CHECK(near(evaluate("lcm(0, 5)"), 0));
    CHECK(near(evaluate("lcm(-3, 5)"), 15));
    CHECK(throwsEvalError([] { evaluate("gcd(1.5, 3)"); }));
    CHECK(throwsEvalError([] { evaluate("gcd(4)"); }));
    CHECK(throwsEvalError([] { evaluate("lcm(1e300, 2)"); }));
    CHECK(near(evaluate("pow(2, 10)"), 1024));
    CHECK(near(evaluate("atan2(1, 1) * 4"), 3.14159265358979323846));
    CHECK(near(evaluate("max(1, min(5, 2 + 1))"), 3));
    CHECK(throwsEvalError([] { evaluate("sqrt(1, 2)"); }));
    CHECK(throwsEvalError([] { evaluate("pow(2)"); }));
    CHECK(throwsEvalError([] { evaluate("max(1,)"); }));
    CHECK(throwsEvalError([] { evaluate("5 % 0"); }));
    CHECK(throwsEvalError([] { evaluate("1 / (2 - 2)"); }));
    CHECK(throwsEvalError([] { evaluate(""); }));
    CHECK(throwsEvalError([] { evaluate("1 +"); }));
    CHECK(throwsEvalError([] { evaluate("1 2"); }));
}

static void testVariables() {
    Environment env;
    CHECK(near(evaluate("x = 3", env), 3));
    CHECK(near(env.at("x"), 3));
    CHECK(near(evaluate("y = x * 2 + 1", env), 7));
    CHECK(near(evaluate("x + y", env), 10));
    CHECK(near(evaluate("x = x + 1", env), 4));  // reads old value
    CHECK(near(evaluate("max(x, y) - min(x, y)", env), 3));
    CHECK(near(evaluateRPN(toRPN(tokenize("r * r * pi")), {{"r", 2}}), 4 * 3.14159265358979323846));

    CHECK(throwsEvalError([&] { evaluate("z + 1", env); }));
    CHECK(throwsEvalError([&] { evaluate("pi = 3", env); }));
    // A failed assignment leaves the old binding untouched.
    CHECK(throwsEvalError([&] { evaluate("x = 1 / 0", env); }));
    CHECK(near(env.at("x"), 4));
    CHECK(throwsParseError([&] { evaluate("x = = 1", env); }));
    CHECK(throwsParseError([&] { evaluate("2 = 1", env); }));
    CHECK(near(evaluate("big = x >= 4", env), 1));
    CHECK(near(evaluate("x == 4", env), 1));

    // ';' separates statements; the last value is returned.
    Environment multi;
    CHECK(near(evaluate("a = 2; b = a * 3; a + b", multi), 8));
    CHECK(near(multi.at("b"), 6));
    CHECK(near(evaluate("1; 2;", multi), 2));
    CHECK(near(evaluate(";; 5 ;", multi), 5));
    CHECK(near(evaluate("7; ;8", multi), 8));
    CHECK(near(evaluate("a = 1; 2 + 3"), 5));  // overload without env
    // Earlier assignments stick even when a later statement fails.
    CHECK(throwsEvalError([&] { evaluate("c = 9; 1 / 0", multi); }));
    CHECK(near(multi.at("c"), 9));
    CHECK(throwsEvalError([&] { evaluate(";", multi); }));
    CHECK(throwsParseError([] { toRPN(tokenize("1; 2")); }));
}

static void testTrigAndHyperbolic() {
    CHECK(near(evaluate("asin(1)"), 3.14159265358979323846 / 2));
    CHECK(near(evaluate("acos(-1)"), 3.14159265358979323846));
    CHECK(near(evaluate("atan(1) * 4"), 3.14159265358979323846));
    CHECK(near(evaluate("sin(asin(0.3))"), 0.3));
    CHECK(near(evaluate("acos(0.5) * 3 - pi"), 0));
    CHECK(near(evaluate("sinh(0)"), 0));
    CHECK(near(evaluate("deg(pi)"), 180));
    CHECK(near(evaluate("rad(180)"), 3.14159265358979323846));
    CHECK(near(evaluate("sin(rad(30))"), 0.5));
    CHECK(near(evaluate("deg(atan(1))"), 45));
    CHECK(near(evaluate("deg(rad(-123.5))"), -123.5));
    CHECK(throwsEvalError([] { evaluate("deg(1, 2)"); }));
    CHECK(near(evaluate("cosh(0)"), 1));
    CHECK(near(evaluate("cosh(2)^2 - sinh(2)^2"), 1));
    CHECK(near(evaluate("tanh(1) - sinh(1) / cosh(1)"), 0));
    CHECK(near(evaluate("tanh(1000)"), 1));  // saturates, no overflow
    CHECK(throwsEvalError([] { evaluate("asin(1.0001)"); }));
    CHECK(throwsEvalError([] { evaluate("acos(-2)"); }));
    CHECK(throwsEvalError([] { evaluate("cosh(1000)"); }));
    CHECK(near(evaluate("asinh(sinh(1.5))"), 1.5));
    CHECK(near(evaluate("acosh(cosh(2))"), 2));
    CHECK(near(evaluate("atanh(tanh(-0.75))"), -0.75));
    CHECK(near(evaluate("asinh(0) + acosh(1) + atanh(0)"), 0));
    CHECK(throwsEvalError([] { evaluate("acosh(0.5)"); }));
    CHECK(throwsEvalError([] { evaluate("atanh(1)"); }));
    CHECK(throwsEvalError([] { evaluate("atanh(-1)"); }));
    CHECK(throwsEvalError([] { evaluate("sinh(-1000)"); }));
    CHECK(throwsEvalError([] { evaluate("atan(1, 2)"); }));
}

static void testSpread() {
    CHECK(near(evaluate("var(2, 4, 4, 4, 5, 5, 7, 9)"), 4));
    CHECK(near(evaluate("stddev(2, 4, 4, 4, 5, 5, 7, 9)"), 2));
    CHECK(near(evaluate("var(3)"), 0));
    CHECK(near(evaluate("stddev(-1, 1)"), 1));
    CHECK(near(evaluate("stddev(1, 2, 3, 4) ^ 2 - var(1, 2, 3, 4)"), 0));
    // Large offsets do not lose precision.
    CHECK(near(evaluate("var(1e9 + 1, 1e9 + 2, 1e9 + 3)"), 2.0 / 3.0));
    CHECK(throwsEvalError([] { evaluate("var()"); }));
    CHECK(throwsEvalError([] { evaluate("stddev()"); }));
}

static void testFlooredMod() {
    CHECK(near(evaluate("mod(7, 3)"), 1));
    CHECK(near(evaluate("mod(-7, 3)"), 2));
    CHECK(near(evaluate("-7 % 3"), -1));  // % keeps the sign of the dividend
    CHECK(near(evaluate("mod(7, -3)"), -2));
    CHECK(near(evaluate("mod(-7, -3)"), -1));
    CHECK(near(evaluate("mod(-6, 3)"), 0));
    CHECK(near(evaluate("mod(5.5, 2)"), 1.5));
    CHECK(near(evaluate("mod(-450, 360)"), 270));
    CHECK(throwsEvalError([] { evaluate("mod(1, 0)"); }));
    CHECK(throwsEvalError([] { evaluate("mod(1)"); }));
}

static void testCombinatorics() {
    CHECK(near(evaluate("ncr(5, 2)"), 10));
    CHECK(near(evaluate("ncr(52, 5)"), 2598960));
    CHECK(near(evaluate("ncr(7, 0) + ncr(7, 7)"), 2));
    CHECK(near(evaluate("ncr(0, 0)"), 1));
    CHECK(near(evaluate("ncr(60, 30)"), 118264581564861424.0));
    CHECK(near(evaluate("npr(5, 2)"), 20));
    CHECK(near(evaluate("npr(6, 6) == 6!"), 1));
    CHECK(near(evaluate("npr(9, 0)"), 1));
    CHECK(near(evaluate("ncr(10, 3) * 3! == npr(10, 3)"), 1));
    CHECK(throwsEvalError([] { evaluate("ncr(3, 4)"); }));
    CHECK(throwsEvalError([] { evaluate("ncr(5, -1)"); }));
    CHECK(throwsEvalError([] { evaluate("npr(4.5, 2)"); }));
    CHECK(throwsEvalError([] { evaluate("ncr(5)"); }));
    CHECK(throwsEvalError([] { evaluate("npr(1000, 400)"); }));
}

static void testRoundDigits() {
    CHECK(near(evaluate("round(3.14159, 2)"), 3.14));
    CHECK(near(evaluate("round(2.5)"), 3));            // one-argument form unchanged
    CHECK(near(evaluate("round(-2.675, 1)"), -2.7));
    CHECK(near(evaluate("round(1234, -2)"), 1200));
    CHECK(near(evaluate("round(1250, -2)"), 1300));
    CHECK(near(evaluate("round(7.5, 0)"), 8));
    CHECK(throwsEvalError([] { evaluate("round(1.5, 0.5)"); }));
    CHECK(throwsEvalError([] { evaluate("round(1, 16)"); }));
    CHECK(throwsEvalError([] { evaluate("round(1, 2, 3)"); }));
}

int main() {
    testLexer();
    testParser();
    testEvaluator();
    testVariables();
    testTrigAndHyperbolic();
    testCombinatorics();
    testSpread();
    testFlooredMod();
    testRoundDigits();
    std::cout << (checks - failures) << "/" << checks << " checks passed\n";
    return failures == 0 ? 0 : 1;
}
