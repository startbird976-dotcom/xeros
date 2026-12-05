#include "../core/lexer.h"
#include <cerrno>
#include <cmath>
#include <cctype>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <iterator>
#include <limits>
#include <map>
#include <set>
#include <string>
#include <utility>
#include <vector>

namespace {
constexpr size_t MAX_SOURCE = 1024 * 1024;
constexpr size_t MAX_VARIABLES = 4096;
constexpr size_t MAX_STRING = 64 * 1024;
constexpr int MAX_TOKENS = 100000;

struct Value {
    enum Kind { NUMBER, STRING } kind = NUMBER;
    double number = 0.0;
    std::string string;
    static Value num(double n) { Value v; v.kind=NUMBER; v.number=n; return v; }
    static Value str(std::string s) { Value v; v.kind=STRING; v.string=std::move(s); return v; }
};

class Runtime {
    std::vector<XToken> tokens;
    size_t pos = 0;
    std::string filename;
    std::map<std::string, Value> vars;
    std::set<std::string> modules;
    bool check_only = false;

    XToken& cur() { return tokens[pos]; }
    bool accept(XTokenKind k) { if (cur().kind == k) { ++pos; return true; } return false; }
    [[noreturn]] void fail(const std::string& msg) {
        const auto& t = cur();
        std::cerr << "[XEROS ERROR] " << filename << ":" << t.line << ":" << t.column << ": " << msg << "\n";
        std::cerr << "  token: " << (t.text[0] ? t.text : "<end of file>") << "\n";
        std::exit(2);
    }
    void require_module(const std::string& m) {
        if (!modules.count(m)) fail("module @" + m + " is not loaded; add @" + m + "; at the top");
    }
    static std::string decode_string(const char* raw) {
        std::string out;
        for (size_t i = 0; raw[i]; ++i) {
            if (raw[i] == '\\' && raw[i+1]) {
                ++i;
                switch (raw[i]) {
                    case 'n': out.push_back('\n'); break;
                    case 't': out.push_back('\t'); break;
                    case 'r': out.push_back('\r'); break;
                    case '\\': out.push_back('\\'); break;
                    case '"': out.push_back('"'); break;
                    default: out.push_back(raw[i]); break;
                }
            } else out.push_back(raw[i]);
        }
        return out;
    }
    std::string string_value() {
        if (accept(X_T_STRING)) {
            std::string s = decode_string(tokens[pos-1].text);
            if (s.size() > MAX_STRING) fail("string exceeds 64 KiB limit");
            return s;
        }
        if (cur().kind == X_T_IDENT && cur().text[0] == '$') {
            std::string name = cur().text + 1; ++pos;
            auto it = vars.find(name);
            if (it == vars.end()) fail("unknown variable '" + name + "'");
            if (it->second.kind != Value::STRING) fail("expected a string value");
            return it->second.string;
        }
        fail("expected a string literal or string variable");
    }
    double number_primary() {
        if (accept(X_T_NUMBER)) {
            char* end = nullptr; errno = 0;
            double n = std::strtod(tokens[pos-1].text, &end);
            if (errno || !end || *end || !std::isfinite(n)) fail("invalid numeric literal");
            return n;
        }
        if (accept(X_T_LPAREN)) {
            double n = expression();
            if (!accept(X_T_RPAREN)) fail("expected ')'");
            return n;
        }
        if (cur().kind == X_T_IDENT && cur().text[0] == '$') {
            std::string name = cur().text + 1;
            auto it = vars.find(name);
            if (it != vars.end() && it->second.kind == Value::NUMBER) { ++pos; return it->second.number; }
            fail("unknown numeric variable '" + name + "'");
        }
        fail("expected a number");
    }
    double term() {
        double n = number_primary();
        while (cur().kind == X_T_STAR || cur().kind == X_T_SLASH) {
            auto op = cur().kind; ++pos; double rhs = number_primary();
            if (op == X_T_SLASH && rhs == 0.0) fail("division by zero");
            n = op == X_T_STAR ? n * rhs : n / rhs;
            if (!std::isfinite(n)) fail("numeric result out of range");
        }
        return n;
    }
    double expression() {
        double n = term();
        while (cur().kind == X_T_PLUS || cur().kind == X_T_MINUS) {
            auto op = cur().kind; ++pos; double rhs = term();
            n = op == X_T_PLUS ? n + rhs : n - rhs;
            if (!std::isfinite(n)) fail("numeric result out of range");
        }
        return n;
    }
    std::string identifier() {
        if (cur().kind != X_T_IDENT) fail("expected variable name");
        std::string name = cur().text; ++pos;
        if (!name.empty() && name[0] == '$') name.erase(0,1);
        if (name.empty() || name[0] == '@' || name[0] == '#') fail("invalid variable name");
        return name;
    }
    void end_statement() { if (!accept(X_T_SEMI)) fail("missing ';' at end of statement"); }
    void print_banner(const std::string& s) {
        if (check_only) return;
        std::cout << s;
        if (s.empty() || s.back() != '\n') std::cout << '\n';
    }
    void run_builtin(const std::string& command) {
        if (command == "banner") {
            require_module("terminal"); print_banner(string_value()); return;
        }
        if (command == "upper" || command == "lower" || command == "len") {
            require_module("string"); std::string s = string_value();
            if (command == "len") { if (!check_only) std::cout << s.size() << '\n'; return; }
            for (char& c : s) {
                unsigned char u = static_cast<unsigned char>(c);
                c = static_cast<char>(command == "upper" ? std::toupper(u) : std::tolower(u));
            }
            if (!check_only) std::cout << s << '\n';
            return;
        }
        if (command == "sqrt" || command == "abs" || command == "floor" || command == "ceil" || command == "round") {
            require_module("math"); double n = expression();
            if (command == "sqrt") { if (n < 0) fail("sqrt domain error: value must be non-negative"); n = std::sqrt(n); }
            else if (command == "abs") n = std::fabs(n);
            else if (command == "floor") n = std::floor(n);
            else if (command == "ceil") n = std::ceil(n);
            else n = std::round(n);
            if (!std::isfinite(n)) fail("math result out of range");
            if (!check_only) std::cout << n << '\n';
            return;
        }
        fail("unknown command '" + command + "'");
    }
public:
    Runtime(std::vector<XToken> t, std::string f, bool check) : tokens(std::move(t)), filename(std::move(f)), check_only(check) {}
    void run() {
        while (cur().kind != X_T_EOF) {
            if (cur().kind != X_T_IDENT) fail("expected command or module declaration");
            std::string command = cur().text; ++pos;
            if (!command.empty() && command[0] == '@') {
                std::string module = command.substr(1);
                static const std::set<std::string> allowed = {"core", "math", "string", "terminal"};
                if (!allowed.count(module)) fail("unknown or unavailable module @" + module);
                modules.insert(module); end_statement(); continue;
            }
            if (!accept(X_T_COLON)) fail("expected ':' after command");
            if (command == "say") {
                if (accept(X_T_STRING)) { if (!check_only) std::cout << decode_string(tokens[pos-1].text) << '\n'; }
                else if (cur().kind == X_T_IDENT && cur().text[0] == '$') {
                    std::string name = identifier(); auto it = vars.find(name);
                    if (it == vars.end()) fail("unknown variable '" + name + "'");
                    if (!check_only) { if (it->second.kind == Value::STRING) std::cout << it->second.string << '\n';
                    else std::cout << it->second.number << '\n'; }
                } else { double n = expression(); if (!check_only) std::cout << n << '\n'; }
            } else if (command == "calc") {
                double n = expression(); if (!check_only) std::cout << n << '\n';
            } else if (command == "let") {
                std::string name = identifier();
                if (vars.count(name)) fail("variable '" + name + "' already exists");
                if (vars.size() >= MAX_VARIABLES) fail("variable limit exceeded");
                if (!accept(X_T_EQUAL)) fail("expected '=' after variable name");
                if (cur().kind == X_T_STRING) vars[name] = Value::str(string_value());
                else vars[name] = Value::num(expression());
            } else if (command == "set") {
                std::string name = identifier(); auto it = vars.find(name);
                if (it == vars.end()) fail("cannot assign unknown variable '" + name + "'");
                if (!accept(X_T_EQUAL)) fail("expected '=' after variable name");
                if (cur().kind == X_T_STRING) it->second = Value::str(string_value());
                else { if (it->second.kind != Value::NUMBER) fail("numeric assignment to string variable"); it->second = Value::num(expression()); }
            } else {
                run_builtin(command);
            }
            end_statement();
        }
    }
};
}

int main(int argc, char** argv) {
    bool check_only = false;
    const char* source_path = nullptr;
    if (argc == 2 && (std::string(argv[1]) == "--version" || std::string(argv[1]) == "-V")) {
        std::cout << "XEROS 0.3.1-dev\n"; return 0;
    }
    if (argc == 2 && (std::string(argv[1]) == "--help" || std::string(argv[1]) == "-h")) {
        std::cout << "XEROS 0.3.1-dev\nUsage: xeros <file.xrs> | xeros run <file.xrs> | xeros check <file.xrs>\n";
        return 0;
    }
    if (argc == 3 && (std::string(argv[1]) == "run" || std::string(argv[1]) == "check")) {
        check_only = std::string(argv[1]) == "check"; source_path = argv[2];
    } else if (argc == 2) source_path = argv[1];
    else { std::cerr << "Usage: xeros <file.xrs> | xeros run <file.xrs> | xeros check <file.xrs>\n"; return 64; }
    std::ifstream in(source_path, std::ios::binary);
    if (!in) { std::cerr << "XEROS: cannot open source file\n"; return 66; }
    std::string source((std::istreambuf_iterator<char>(in)), {});
    if (source.size() > MAX_SOURCE) { std::cerr << "XEROS: source exceeds 1 MiB limit\n"; return 65; }
    std::vector<XToken> tokens(std::min(source.size()+1, static_cast<size_t>(MAX_TOKENS)));
    int lex_line = 1, lex_column = 1;
    int count = xrs_lex(source.c_str(), tokens.data(), static_cast<int>(tokens.size()), &lex_line, &lex_column);
    if (count < 0) {
        std::cerr << "[XEROS ERROR] " << source_path << ":" << lex_line << ":" << lex_column
                  << ": lexer error (invalid character, oversized token, or unterminated string)\n";
        return 2;
    }
    tokens.resize(static_cast<size_t>(count));
    Runtime vm(std::move(tokens), source_path, check_only); vm.run();
    if (check_only) std::cout << "OK: " << source_path << " passed validation\n";
    return 0;
}
