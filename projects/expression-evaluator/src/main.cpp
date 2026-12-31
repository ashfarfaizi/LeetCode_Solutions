// Command-line front end.
//   calc "1 + 2 * 3"     evaluate the arguments as one expression and exit
//   calc --rpn "1 + 2"   print the expression in RPN instead of evaluating it
//   calc                 read expressions line by line from stdin (REPL)
//   calc --help          print a summary of the syntax and exit
//
// In the REPL, variables persist between lines ("x = 4", then "x * 2"),
// "ans" holds the last successful result, "vars" lists the bindings,
// "del NAME..." removes bindings, "clear" removes them all and "help"
// prints the syntax summary.
#include <iostream>
#include <sstream>
#include <string>

#include "evaluator.hpp"
#include "parser.hpp"

namespace {
bool evalAndPrint(const std::string& line, expr::Environment& env) {
    try {
        double result = expr::evaluate(line, env);
        env["ans"] = result;
        std::cout << result << '\n';
        return true;
    } catch (const expr::ParseError& e) {
        std::cerr << "parse error: " << e.what() << '\n';
    } catch (const expr::EvalError& e) {
        std::cerr << "eval error: " << e.what() << '\n';
    }
    return false;
}

bool printRPN(const std::string& line) {
    try {
        std::cout << expr::rpnToString(expr::toRPN(expr::tokenize(line))) << '\n';
        return true;
    } catch (const expr::ParseError& e) {
        std::cerr << "parse error: " << e.what() << '\n';
    }
    return false;
}

void printHelp(std::ostream& out) {
    out << "usage: calc [--rpn] [EXPRESSION...] | calc --help\n"
           "\n"
           "operators (loosest first):  ||  &&  < <= > >= == !=  + -  * / %  unary -  ^  postfix !\n"
           "numbers:    42  3.5  .5  1e3  2.5E-4  0xFF  0b1010\n"
           "constants:  pi  e\n"
           "functions:  sqrt cbrt abs sign exp ln log10 log2 sin cos tan asin acos atan floor ceil round trunc not\n"
           "            sinh cosh tanh asinh acosh atanh\n"
           "            deg rad (radians <-> degrees)\n"
           "            pow hypot atan2 log mod gcd lcm ncr npr (2 args), if(cond, a, b), clamp(x, lo, hi),\n"
           "            lerp(a, b, t), invlerp(a, b, x),\n"
           "            min max sum avg median var stddev (1+ args)\n"
           "            percentile(p, x1, ..., xn) (p in [0, 100])\n"
           "statements: name = expr   assigns; separate several with ';'\n"
           "\n"
           "REPL commands: vars, del NAME..., clear, help, exit/quit; 'ans' is the last result\n";
}

std::string trim(const std::string& s) {
    auto b = s.find_first_not_of(" \t\r");
    if (b == std::string::npos) return "";
    auto e = s.find_last_not_of(" \t\r");
    return s.substr(b, e - b + 1);
}
}  // namespace

int main(int argc, char** argv) {
    expr::Environment env;
    if (argc > 1) {
        int first = 1;
        if (std::string(argv[1]) == "--help" || std::string(argv[1]) == "-h") {
            printHelp(std::cout);
            return 0;
        }
        bool rpnOnly = std::string(argv[1]) == "--rpn";
        if (rpnOnly) ++first;
        std::string expression;
        for (int i = first; i < argc; ++i) {
            if (i > first) expression += ' ';
            expression += argv[i];
        }
        bool ok = rpnOnly ? printRPN(expression) : evalAndPrint(expression, env);
        return ok ? 0 : 1;
    }

    std::string line;
    while (std::cout << "> " << std::flush, std::getline(std::cin, line)) {
        line = trim(line);
        if (line == "quit" || line == "exit") break;
        if (line.empty()) continue;
        if (line == "vars") {
            if (env.empty()) std::cout << "(no variables)\n";
            for (const auto& [name, value] : env) std::cout << name << " = " << value << '\n';
            continue;
        }
        if (line == "help") {
            printHelp(std::cout);
            continue;
        }
        if (line == "clear") {
            env.clear();
            continue;
        }
        if (line.rfind("del ", 0) == 0) {
            std::istringstream names(line.substr(4));
            std::string name;
            while (names >> name)
                if (env.erase(name) == 0) std::cerr << "no variable '" << name << "'\n";
            continue;
        }
        evalAndPrint(line, env);
    }
    return 0;
}
