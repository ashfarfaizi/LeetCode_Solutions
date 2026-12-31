#include "evaluator.hpp"

#include <algorithm>
#include <cmath>
#include <iterator>
#include <numeric>

#include "parser.hpp"

namespace expr {

namespace {
double apply(char op, double a, double b) {
    switch (op) {
        case '+': return a + b;
        case '-': return a - b;
        case '*': return a * b;
        case '/':
            if (b == 0.0) throw EvalError("division by zero");
            return a / b;
        case '%':
            if (b == 0.0) throw EvalError("modulo by zero");
            return std::fmod(a, b);  // result takes the sign of a, like C++ %
        case '^': return std::pow(a, b);
        // Comparisons yield 1 for true and 0 for false; equality is exact.
        case '<': return a < b ? 1.0 : 0.0;
        case '>': return a > b ? 1.0 : 0.0;
        case 'l': return a <= b ? 1.0 : 0.0;
        case 'g': return a >= b ? 1.0 : 0.0;
        case 'E': return a == b ? 1.0 : 0.0;
        case 'N': return a != b ? 1.0 : 0.0;
        // Logical operators treat any non-zero value as true. Both operands
        // are always evaluated (no short-circuiting).
        case 'A': return (a != 0.0 && b != 0.0) ? 1.0 : 0.0;
        case 'O': return (a != 0.0 || b != 0.0) ? 1.0 : 0.0;
    }
    throw EvalError("unknown operator '" + operatorText(op) + "'");
}

constexpr double kPi = 3.14159265358979323846;

double factorial(double x) {
    // 170! is the largest factorial that fits in a double.
    if (x < 0 || x != std::floor(x)) throw EvalError("factorial of non-integer or negative number");
    if (x > 170) throw EvalError("factorial overflow");
    double result = 1.0;
    for (int i = 2; i <= static_cast<int>(x); ++i) result *= i;
    return result;
}

void expectArgs(const std::string& name, std::size_t got, std::size_t want) {
    if (got != want)
        throw EvalError(name + "() takes " + std::to_string(want) + " argument" +
                        (want == 1 ? "" : "s") + ", got " + std::to_string(got));
}

double call(const std::string& name, const std::vector<double>& args) {
    if (name == "min" || name == "max") {
        if (args.empty()) throw EvalError(name + "() needs at least one argument");
        return name == "min" ? *std::min_element(args.begin(), args.end())
                             : *std::max_element(args.begin(), args.end());
    }
    if (name == "sum" || name == "avg") {
        if (args.empty()) throw EvalError(name + "() needs at least one argument");
        double total = std::accumulate(args.begin(), args.end(), 0.0);
        return name == "sum" ? total : total / static_cast<double>(args.size());
    }
    if (name == "prod") {
        // Product of all arguments; overflow to infinity is an eval error,
        // matching how factorial and ncr report it.
        if (args.empty()) throw EvalError("prod() needs at least one argument");
        double p = 1.0;
        for (double v : args) p *= v;
        if (std::isinf(p)) throw EvalError("prod() overflow");
        return p;
    }
    if (name == "gmean" || name == "hmean") {
        // Geometric mean (n-th root of the product, computed via logs so it
        // cannot overflow) and harmonic mean (n over the sum of reciprocals).
        // Both are only defined here for strictly positive arguments.
        if (args.empty()) throw EvalError(name + "() needs at least one argument");
        for (double v : args)
            if (v <= 0) throw EvalError(name + "() needs positive arguments");
        const double n = static_cast<double>(args.size());
        double acc = 0.0;
        for (double v : args) acc += name == "gmean" ? std::log(v) : 1.0 / v;
        return name == "gmean" ? std::exp(acc / n) : n / acc;
    }
    if (name == "rms") {
        // Root mean square: sqrt of the mean of the squares. Each value is
        // scaled by the largest magnitude first so big inputs cannot
        // overflow when squared.
        if (args.empty()) throw EvalError("rms() needs at least one argument");
        double scale = 0.0;
        for (double v : args) scale = std::max(scale, std::fabs(v));
        if (scale == 0.0) return 0.0;
        double squares = 0.0;
        for (double v : args) squares += (v / scale) * (v / scale);
        return scale * std::sqrt(squares / static_cast<double>(args.size()));
    }
    if (name == "range") {
        // Spread of the arguments: largest minus smallest.
        if (args.empty()) throw EvalError("range() needs at least one argument");
        auto [lo, hi] = std::minmax_element(args.begin(), args.end());
        return *hi - *lo;
    }
    if (name == "mad") {
        // Mean absolute deviation: average distance of each value from the
        // mean. Less sensitive to a single outlier than stddev.
        if (args.empty()) throw EvalError("mad() needs at least one argument");
        const double n = static_cast<double>(args.size());
        const double mean = std::accumulate(args.begin(), args.end(), 0.0) / n;
        double dev = 0.0;
        for (double v : args) dev += std::fabs(v - mean);
        return dev / n;
    }
    if (name == "median") {
        // Middle value of the sorted arguments; the mean of the two middle
        // values when there is an even number of them.
        if (args.empty()) throw EvalError("median() needs at least one argument");
        std::vector<double> v = args;
        std::sort(v.begin(), v.end());
        const std::size_t mid = v.size() / 2;
        return v.size() % 2 == 1 ? v[mid] : (v[mid - 1] + v[mid]) / 2.0;
    }
    if (name == "percentile") {
        // percentile(p, x1, ..., xn): the p-th percentile (0 <= p <= 100) of
        // the values, interpolating linearly between the two nearest ranks
        // (the same rule as numpy's default), so percentile(50, ...) equals
        // median(...), percentile(0, ...) the minimum and 100 the maximum.
        if (args.size() < 2) throw EvalError("percentile() needs p and at least one value");
        const double p = args[0];
        if (!(p >= 0.0 && p <= 100.0)) throw EvalError("percentile() p must be in [0, 100]");
        std::vector<double> v(args.begin() + 1, args.end());
        std::sort(v.begin(), v.end());
        const double rank = p / 100.0 * static_cast<double>(v.size() - 1);
        const std::size_t lo = static_cast<std::size_t>(std::floor(rank));
        const std::size_t hi = std::min(lo + 1, v.size() - 1);
        return v[lo] + (v[hi] - v[lo]) * (rank - static_cast<double>(lo));
    }
    if (name == "var" || name == "stddev") {
        // Population variance / standard deviation, computed around the
        // mean in two passes to avoid cancellation for large values.
        if (args.empty()) throw EvalError(name + "() needs at least one argument");
        const double n = static_cast<double>(args.size());
        const double mean = std::accumulate(args.begin(), args.end(), 0.0) / n;
        double squares = 0.0;
        for (double v : args) squares += (v - mean) * (v - mean);
        return name == "var" ? squares / n : std::sqrt(squares / n);
    }
    if (name == "pow" || name == "hypot" || name == "atan2") {
        expectArgs(name, args.size(), 2);
        if (name == "pow") return std::pow(args[0], args[1]);
        if (name == "hypot") return std::hypot(args[0], args[1]);
        return std::atan2(args[0], args[1]);
    }
    if (name == "log") {
        // log(x, base): logarithm of x in an arbitrary base.
        expectArgs(name, args.size(), 2);
        double x = args[0], base = args[1];
        if (x <= 0) throw EvalError("log of non-positive number");
        if (base <= 0 || base == 1.0) throw EvalError("log() base must be positive and not 1");
        return std::log(x) / std::log(base);
    }
    if (name == "mod") {
        // mod(a, b): floored modulo, whose result takes the sign of b (like
        // Python's %), so mod(-7, 3) is 2 where -7 % 3 is -1. Handy for
        // wrapping indices and angles into a range.
        expectArgs(name, args.size(), 2);
        if (args[1] == 0.0) throw EvalError("modulo by zero");
        double r = std::fmod(args[0], args[1]);
        if (r != 0.0 && (r < 0) != (args[1] < 0)) r += args[1];
        return r;
    }
    if (name == "if") {
        // if(cond, a, b): a when cond is non-zero, else b. All three
        // arguments are evaluated before the call.
        expectArgs(name, args.size(), 3);
        return args[0] != 0.0 ? args[1] : args[2];
    }
    if (name == "clamp") {
        // clamp(x, lo, hi): x limited to the closed range [lo, hi].
        expectArgs(name, args.size(), 3);
        if (args[1] > args[2]) throw EvalError("clamp() needs lo <= hi");
        return std::clamp(args[0], args[1], args[2]);
    }
    if (name == "lerp") {
        // lerp(a, b, t): the point a fraction t of the way from a to b;
        // t outside [0, 1] extrapolates.
        expectArgs(name, args.size(), 3);
        return args[0] + (args[1] - args[0]) * args[2];
    }
    if (name == "invlerp") {
        // invlerp(a, b, x): the fraction t with lerp(a, b, t) == x.
        expectArgs(name, args.size(), 3);
        if (args[0] == args[1]) throw EvalError("invlerp() needs a != b");
        return (args[2] - args[0]) / (args[1] - args[0]);
    }
    if (name == "gcd" || name == "lcm") {
        expectArgs(name, args.size(), 2);
        for (double v : args)
            if (v != std::floor(v) || std::fabs(v) > 9007199254740992.0)  // 2^53
                throw EvalError(name + "() needs integer arguments");
        auto a = static_cast<long long>(std::fabs(args[0]));
        auto b = static_cast<long long>(std::fabs(args[1]));
        long long g = std::gcd(a, b);
        if (name == "gcd") return static_cast<double>(g);
        if (g == 0) return 0.0;  // lcm(0, x) == 0
        return static_cast<double>(a / g) * static_cast<double>(b);
    }

    if (name == "ncr" || name == "npr") {
        // ncr(n, k): ways to choose k of n items; npr(n, k): ordered
        // arrangements of k of n items. Both need integers 0 <= k <= n.
        expectArgs(name, args.size(), 2);
        double n = args[0], k = args[1];
        if (n != std::floor(n) || k != std::floor(k) || k < 0 || n < k)
            throw EvalError(name + "() needs integers with 0 <= k <= n");
        if (name == "ncr") k = std::min(k, n - k);  // C(n, k) == C(n, n - k)
        double result = 1.0;
        for (double i = 1; i <= k; ++i) {
            // Multiplying before dividing keeps every partial ncr result an
            // exact integer while it fits in 53 bits.
            result = name == "ncr" ? result * (n - k + i) / i : result * (n - k + i);
            if (std::isinf(result)) throw EvalError(name + "() overflow");
        }
        return result;
    }
    if (name == "round" && args.size() == 2) {
        // round(x, digits): x rounded half away from zero to `digits`
        // decimal places; negative digits round to tens, hundreds, ...
        double digits = args[1];
        if (digits != std::floor(digits) || std::fabs(digits) > 15)
            throw EvalError("round() digits must be an integer in [-15, 15]");
        double scale = std::pow(10.0, digits);
        return std::round(args[0] * scale) / scale;
    }
    static const char* const unary[] = {"sqrt",  "cbrt", "ln",    "log10", "abs",
                                        "exp",   "sin",  "cos",   "tan",   "floor",
                                        "ceil",  "round", "trunc", "sign", "not",
                                        "asin",  "acos", "atan",  "sinh",  "cosh",
                                        "tanh",  "deg",  "rad",   "log2",  "asinh",
                                        "acosh", "atanh"};
    if (std::find(std::begin(unary), std::end(unary), name) == std::end(unary))
        throw EvalError("unknown function '" + name + "'");
    expectArgs(name, args.size(), 1);
    double x = args[0];
    if (name == "sqrt") {
        if (x < 0) throw EvalError("sqrt of negative number");
        return std::sqrt(x);
    }
    if (name == "ln" || name == "log10" || name == "log2") {
        if (x <= 0) throw EvalError(name + " of non-positive number");
        if (name == "ln") return std::log(x);
        return name == "log10" ? std::log10(x) : std::log2(x);
    }
    if (name == "cbrt") return std::cbrt(x);
    if (name == "abs") return std::fabs(x);
    if (name == "not") return x == 0.0 ? 1.0 : 0.0;
    if (name == "sign") return x > 0 ? 1.0 : (x < 0 ? -1.0 : 0.0);
    if (name == "trunc") return std::trunc(x);
    if (name == "exp") return std::exp(x);
    if (name == "sin") return std::sin(x);
    if (name == "cos") return std::cos(x);
    if (name == "tan") return std::tan(x);
    if (name == "asin" || name == "acos") {
        if (x < -1.0 || x > 1.0) throw EvalError(name + " argument outside [-1, 1]");
        return name == "asin" ? std::asin(x) : std::acos(x);
    }
    if (name == "atan") return std::atan(x);
    // Angle conversions, so degree-based input works with the radian trig
    // functions: sin(rad(30)) is 0.5 and deg(atan(1)) is 45.
    if (name == "deg") return x * (180.0 / kPi);
    if (name == "rad") return x * (kPi / 180.0);
    if (name == "sinh" || name == "cosh") {
        double r = name == "sinh" ? std::sinh(x) : std::cosh(x);
        if (!std::isfinite(r)) throw EvalError(name + " overflow");
        return r;
    }
    if (name == "tanh") return std::tanh(x);
    // Inverse hyperbolics: acosh needs x >= 1, atanh needs -1 < x < 1.
    if (name == "asinh") return std::asinh(x);
    if (name == "acosh") {
        if (x < 1.0) throw EvalError("acosh argument below 1");
        return std::acosh(x);
    }
    if (name == "atanh") {
        if (x <= -1.0 || x >= 1.0) throw EvalError("atanh argument outside (-1, 1)");
        return std::atanh(x);
    }
    if (name == "floor") return std::floor(x);
    if (name == "ceil") return std::ceil(x);
    return std::round(x);
}

bool isConstant(const std::string& name) { return name == "pi" || name == "e"; }

double lookup(const std::string& name, const Environment& env) {
    auto it = env.find(name);
    if (it != env.end()) return it->second;
    if (name == "pi") return 3.14159265358979323846;
    if (name == "e") return 2.71828182845904523536;
    throw EvalError("unknown identifier '" + name + "'");
}
}  // namespace

double evaluateRPN(const std::vector<Token>& rpn, const Environment& env) {
    std::vector<double> stack;
    for (const Token& t : rpn) {
        if (t.type == TokenType::Number) {
            stack.push_back(t.value);
            continue;
        }
        if (t.type == TokenType::Identifier) {
            stack.push_back(lookup(t.name, env));
            continue;
        }
        if (t.type == TokenType::Function) {
            auto argc = static_cast<std::size_t>(t.value);
            if (stack.size() < argc) throw EvalError("malformed expression");
            std::vector<double> args(stack.end() - static_cast<std::ptrdiff_t>(argc), stack.end());
            stack.resize(stack.size() - argc);
            stack.push_back(call(t.name, args));
            continue;
        }
        if (t.type == TokenType::Operator && t.op == '!' && !stack.empty()) {
            stack.back() = factorial(stack.back());
            continue;
        }
        if (t.type == TokenType::Operator && t.op == 'u' && !stack.empty()) {
            stack.back() = -stack.back();
            continue;
        }
        if (t.type != TokenType::Operator || stack.size() < 2)
            throw EvalError("malformed expression");
        double b = stack.back(); stack.pop_back();
        double a = stack.back(); stack.pop_back();
        stack.push_back(apply(t.op, a, b));
    }
    if (stack.size() != 1) throw EvalError("malformed expression");
    return stack.back();
}

// One statement: either "name = expr" or a plain expression.
static double evaluateStatement(std::vector<Token> tokens, Environment& env) {
    if (tokens.size() >= 2 && tokens[0].type == TokenType::Identifier &&
        tokens[1].type == TokenType::Assign) {
        const std::string name = tokens[0].name;
        if (isConstant(name)) throw EvalError("cannot assign to constant '" + name + "'");
        tokens.erase(tokens.begin(), tokens.begin() + 2);
        double value = evaluateRPN(toRPN(tokens), env);
        env[name] = value;  // only stored once evaluation succeeded
        return value;
    }
    return evaluateRPN(toRPN(tokens), env);
}

double evaluate(const std::string& expression) {
    Environment scratch;
    return evaluate(expression, scratch);
}

double evaluate(const std::string& expression, Environment& env) {
    std::vector<Token> tokens = tokenize(expression);
    // Split on ';' and run each non-empty statement in order; the value of
    // the last one is the result. Assignments made by earlier statements
    // are kept even if a later statement fails.
    std::vector<std::vector<Token>> statements(1);
    for (const Token& t : tokens) {
        if (t.type == TokenType::Semicolon) {
            if (!statements.back().empty()) statements.emplace_back();
        } else {
            statements.back().push_back(t);
        }
    }
    if (statements.size() > 1 && statements.back().empty()) statements.pop_back();
    double result = 0.0;
    for (const auto& statement : statements) result = evaluateStatement(statement, env);
    return result;
}

}  // namespace expr
