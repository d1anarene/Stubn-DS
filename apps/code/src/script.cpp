#include "script.hpp"

#include <algorithm>
#include <array>
#include <cstring>

#include "stubn/gfx/font.hpp"
#include "stubn/ui/input.hpp"
#include "stubn/ui/theme.hpp"

namespace scode {

namespace {

using gfx::Color;
using gfx::hex;
namespace c = stubn::ui::tokens::color;

// ---------------------------------------------------------------- tokens

enum class Tok : std::uint8_t { Number, Word, Text, Symbol, End };

struct Token {
    Tok kind = Tok::End;
    std::string_view text;
    std::int32_t value = 0;
};

bool isAlpha(char ch) {
    return (ch >= 'a' && ch <= 'z') || (ch >= 'A' && ch <= 'Z') || ch == '_';
}
bool isDigit(char ch) {
    return ch >= '0' && ch <= '9';
}

/// Splits one source line. Returns false on a character Zirbl doesn't know
/// or an unterminated string.
bool tokenize(std::string_view line, std::vector<Token>& out) {
    out.clear();
    std::size_t i = 0;
    while (i < line.size()) {
        const char ch = line[i];
        if (ch == ' ' || ch == '\t' || ch == '\r') {
            ++i;
        } else if (ch == '#') {
            break;  // comment
        } else if (isDigit(ch)) {
            std::uint32_t v = 0;
            const std::size_t start = i;
            while (i < line.size() && isDigit(line[i])) {
                const auto digit = static_cast<std::uint32_t>(line[i] - '0');
                if (v > (0x7FFFFFFFu - digit) / 10u) return false;  // too big
                v = v * 10u + digit;
                ++i;
            }
            if (i < line.size() && isAlpha(line[i])) return false;  // "3x"
            out.push_back(
                {Tok::Number, line.substr(start, i - start), static_cast<std::int32_t>(v)});
        } else if (isAlpha(ch)) {
            const std::size_t start = i;
            while (i < line.size() && (isAlpha(line[i]) || isDigit(line[i]))) ++i;
            out.push_back({Tok::Word, line.substr(start, i - start), 0});
        } else if (ch == '"') {
            const std::size_t start = ++i;
            while (i < line.size() && line[i] != '"') ++i;
            if (i >= line.size()) return false;
            out.push_back({Tok::Text, line.substr(start, i - start), 0});
            ++i;
        } else {
            static constexpr std::string_view kTwo[] = {"<=", ">=", "<>", "==", "!="};
            bool two = false;
            for (std::string_view s : kTwo) {
                if (line.substr(i, 2) == s) {
                    out.push_back({Tok::Symbol, s, 0});
                    i += 2;
                    two = true;
                    break;
                }
            }
            if (two) continue;
            if (std::strchr("()+-*/%=<>,", ch) == nullptr) return false;
            out.push_back({Tok::Symbol, line.substr(i, 1), 0});
            ++i;
        }
    }
    out.push_back({Tok::End, {}, 0});
    return true;
}

// ---------------------------------------------------------------- program

enum Op : std::uint8_t {
    kPush,
    kLoad,
    kNeg,
    kNot,
    kAdd,
    kSub,
    kMul,
    kDiv,
    kMod,
    kEq,
    kNe,
    kLt,
    kGt,
    kLe,
    kGe,
    kAnd,
    kOr,
    kRnd,
    kAbs,
    kKey,
};

// Statement kinds. Block statements use Stmt::jump:
//   If      -> its Else or End      (taken when the condition is false)
//   Else    -> its End              (taken when reached from the if-part)
//   While   -> its End              (taken when the condition is false)
//   EndLoop -> its While            (always)
//   For     -> its End              (taken when the range is empty)
//   EndFor  -> its For              (loops back while in range)
enum Kind : std::uint8_t {
    kAssign,
    kPrint,
    kCls,
    kColor,
    kPlot,
    kRect,
    kLine,
    kWait,
    kIf,
    kElse,
    kEndIf,
    kWhile,
    kEndLoop,
    kFor,
    kEndFor,
};

constexpr int kMaxStack = 32;

struct Command {
    std::string_view word;
    Kind kind;
    int minArgs;
    int maxArgs;
};
constexpr Command kCommands[] = {
    {"print", kPrint, 0, 8}, {"cls", kCls, 0, 1},   {"color", kColor, 1, 1}, {"plot", kPlot, 3, 3},
    {"rect", kRect, 5, 5},   {"line", kLine, 5, 5}, {"wait", kWait, 1, 1},
};

constexpr std::string_view kKeywords[] = {"print", "cls",  "color", "plot", "rect",  "line", "wait",
                                          "if",    "then", "else",  "end",  "while", "for",  "to",
                                          "step",  "and",  "or",    "not",  "rnd",   "abs",  "key"};

class Compiler {
public:
    Compiler(Program& p) : p_(p) {}

    Diagnostic compileLine(std::string_view text, int lineNo) {
        line_ = lineNo;
        if (!tokenize(text, toks_)) return {Problem::Syntax, lineNo};
        pos_ = 0;
        if (peek().kind == Tok::End) return {};  // blank or comment
        if (p_.stmts.size() >= static_cast<std::size_t>(Machine::kMaxLines)) {
            return {Problem::TooBig, lineNo};
        }
        const Token first = next();
        if (first.kind != Tok::Word) return {Problem::Syntax, lineNo};
        Program::Stmt st;
        st.line = static_cast<std::uint16_t>(lineNo);
        st.firstExpr = static_cast<std::uint32_t>(p_.exprs.size());
        const std::string_view w = first.text;
        Problem prob = Problem::None;

        if (w == "if" || w == "while") {
            st.kind = w == "if" ? kIf : kWhile;
            prob = expr(st);
            if (prob == Problem::None && w == "if" && peekWord("then")) ++pos_;
            if (prob == Problem::None) open_.push_back(static_cast<int>(p_.stmts.size()));
        } else if (w == "else") {
            if (open_.empty() || p_.stmts[static_cast<std::size_t>(open_.back())].kind != kIf) {
                return {Problem::StrayEnd, lineNo};
            }
            st.kind = kElse;
            p_.stmts[static_cast<std::size_t>(open_.back())].jump =
                static_cast<std::int32_t>(p_.stmts.size());
            open_.back() = static_cast<int>(p_.stmts.size());
        } else if (w == "end") {
            if (open_.empty()) return {Problem::StrayEnd, lineNo};
            const int opener = open_.back();
            open_.pop_back();
            Program::Stmt& o = p_.stmts[static_cast<std::size_t>(opener)];
            const auto here = static_cast<std::int32_t>(p_.stmts.size());
            if (o.kind == kWhile) {
                st.kind = kEndLoop;
                st.jump = opener;
            } else if (o.kind == kFor) {
                st.kind = kEndFor;
                st.jump = opener;
                st.var = o.var;
            } else {
                st.kind = kEndIf;
            }
            o.jump = here;
        } else if (w == "for") {
            st.kind = kFor;
            if (peek().kind != Tok::Word || isKeyword(peek().text))
                return {Problem::Syntax, lineNo};
            prob = slot(next().text, st.var);
            if (prob == Problem::None && !take("=")) prob = Problem::Syntax;
            if (prob == Problem::None) prob = expr(st);
            if (prob == Problem::None && !takeWord("to")) prob = Problem::Syntax;
            if (prob == Problem::None) prob = expr(st);
            if (prob == Problem::None && takeWord("step")) prob = expr(st);
            if (prob == Problem::None) open_.push_back(static_cast<int>(p_.stmts.size()));
        } else if (const Command* cmd = command(w)) {
            st.kind = cmd->kind;
            int args = 0;
            if (peek().kind != Tok::End) {
                do {
                    if (cmd->kind == kPrint && peek().kind == Tok::Text) {
                        Program::Expr e;
                        e.start = static_cast<std::uint32_t>(p_.texts.size());
                        p_.texts.emplace_back(next().text);
                        p_.exprs.push_back(e);
                        ++st.exprCount;
                    } else {
                        prob = expr(st);
                        if (prob != Problem::None) break;
                    }
                    ++args;
                } while (args < cmd->maxArgs && take(","));
            }
            if (prob == Problem::None && (args < cmd->minArgs)) prob = Problem::Syntax;
        } else if (!isKeyword(w) && peekSym("=")) {
            ++pos_;
            st.kind = kAssign;
            prob = slot(w, st.var);
            if (prob == Problem::None) prob = expr(st);
        } else {
            return {isKeyword(w) ? Problem::Syntax : Problem::UnknownWord, lineNo};
        }
        if (prob == Problem::None && peek().kind != Tok::End) prob = Problem::Syntax;
        if (prob != Problem::None) return {prob, lineNo};
        p_.stmts.push_back(st);
        return {};
    }

    Diagnostic finish() {
        if (!open_.empty()) {
            return {Problem::MissingEnd, p_.stmts[static_cast<std::size_t>(open_.back())].line};
        }
        return {};
    }

private:
    static const Command* command(std::string_view w) {
        for (const Command& cmd : kCommands) {
            if (cmd.word == w) return &cmd;
        }
        return nullptr;
    }

    const Token& peek() const { return toks_[pos_]; }
    Token next() {
        Token t = toks_[pos_];
        if (t.kind != Tok::End) ++pos_;
        return t;
    }
    bool peekSym(std::string_view s) const {
        return peek().kind == Tok::Symbol && peek().text == s;
    }
    bool peekWord(std::string_view s) const { return peek().kind == Tok::Word && peek().text == s; }
    bool take(std::string_view s) {
        if (!peekSym(s)) return false;
        ++pos_;
        return true;
    }
    bool takeWord(std::string_view s) {
        if (!peekWord(s)) return false;
        ++pos_;
        return true;
    }

    Problem slot(std::string_view name, std::int16_t& out) {
        for (std::size_t i = 0; i < p_.names.size(); ++i) {
            if (p_.names[i] == name) {
                out = static_cast<std::int16_t>(i);
                return Problem::None;
            }
        }
        if (p_.names.size() >= static_cast<std::size_t>(Machine::kMaxVariables)) {
            return Problem::TooManyNames;
        }
        out = static_cast<std::int16_t>(p_.names.size());
        p_.names.emplace_back(name);
        return Problem::None;
    }

    void emit(std::uint8_t code, std::int32_t value = 0) { p_.ops.push_back({code, value}); }

    /// Parses one expression into the statement's expression list.
    Problem expr(Program::Stmt& st) {
        Program::Expr e;
        e.start = static_cast<std::uint32_t>(p_.ops.size());
        problem_ = Problem::None;
        orExpr();
        if (problem_ != Problem::None) return problem_;
        const std::size_t n = p_.ops.size() - e.start;
        if (n == 0 || n > 0xFFFF) return Problem::Syntax;
        e.count = static_cast<std::uint16_t>(n);
        // Simulate the stack so the machine never overflows its fixed one.
        int depth = 0;
        for (std::size_t i = e.start; i < p_.ops.size(); ++i) {
            const std::uint8_t op = p_.ops[i].code;
            if (op == kPush || op == kLoad || op == kKey) {
                ++depth;
            } else if (op >= kAdd && op <= kOr) {
                --depth;
            }
            if (depth > kMaxStack) return Problem::TooBig;
        }
        p_.exprs.push_back(e);
        ++st.exprCount;
        return Problem::None;
    }

    void orExpr() {
        andExpr();
        while (problem_ == Problem::None && takeWord("or")) {
            andExpr();
            emit(kOr);
        }
    }
    void andExpr() {
        notExpr();
        while (problem_ == Problem::None && takeWord("and")) {
            notExpr();
            emit(kAnd);
        }
    }
    void notExpr() {
        if (takeWord("not")) {
            notExpr();
            emit(kNot);
            return;
        }
        compare();
    }
    void compare() {
        sum();
        struct Cmp {
            std::string_view sym;
            Op op;
        };
        static constexpr Cmp kCmp[] = {{"=", kEq}, {"==", kEq}, {"<>", kNe}, {"!=", kNe},
                                       {"<", kLt}, {">", kGt},  {"<=", kLe}, {">=", kGe}};
        while (problem_ == Problem::None && peek().kind == Tok::Symbol) {
            const Cmp* found = nullptr;
            for (const Cmp& cmp : kCmp) {
                if (peek().text == cmp.sym) found = &cmp;
            }
            if (found == nullptr) return;
            ++pos_;
            sum();
            emit(found->op);
        }
    }
    void sum() {
        product();
        while (problem_ == Problem::None) {
            if (take("+")) {
                product();
                emit(kAdd);
            } else if (take("-")) {
                product();
                emit(kSub);
            } else {
                return;
            }
        }
    }
    void product() {
        unary();
        while (problem_ == Problem::None) {
            if (take("*")) {
                unary();
                emit(kMul);
            } else if (take("/")) {
                unary();
                emit(kDiv);
            } else if (take("%")) {
                unary();
                emit(kMod);
            } else {
                return;
            }
        }
    }
    void unary() {
        if (take("-")) {
            unary();
            emit(kNeg);
            return;
        }
        if (take("+")) {
            unary();
            return;
        }
        primary();
    }
    void primary() {
        if (problem_ != Problem::None) return;
        const Token t = next();
        if (t.kind == Tok::Number) {
            emit(kPush, t.value);
        } else if (t.kind == Tok::Symbol && t.text == "(") {
            orExpr();
            if (problem_ == Problem::None && !take(")")) problem_ = Problem::Syntax;
        } else if (t.kind == Tok::Word && (t.text == "rnd" || t.text == "abs")) {
            if (!take("(")) {
                problem_ = Problem::Syntax;
                return;
            }
            orExpr();
            if (problem_ == Problem::None && !take(")")) problem_ = Problem::Syntax;
            emit(t.text == "rnd" ? kRnd : kAbs);
        } else if (t.kind == Tok::Word && t.text == "key") {
            if (!take("(") || !take(")")) {
                problem_ = Problem::Syntax;
                return;
            }
            emit(kKey);
        } else if (t.kind == Tok::Word && !isKeyword(t.text)) {
            std::int16_t s = -1;
            problem_ = slot(t.text, s);
            emit(kLoad, s);
        } else {
            problem_ = Problem::Syntax;
        }
    }

    Program& p_;
    std::vector<Token> toks_;
    std::size_t pos_ = 0;
    int line_ = 0;
    std::vector<int> open_;  ///< Open block statements.
    Problem problem_ = Problem::None;
};

std::int32_t wrapAdd(std::int32_t a, std::int32_t b) {
    return static_cast<std::int32_t>(static_cast<std::uint32_t>(a) + static_cast<std::uint32_t>(b));
}
std::int32_t wrapSub(std::int32_t a, std::int32_t b) {
    return static_cast<std::int32_t>(static_cast<std::uint32_t>(a) - static_cast<std::uint32_t>(b));
}
std::int32_t wrapMul(std::int32_t a, std::int32_t b) {
    return static_cast<std::int32_t>(static_cast<std::uint32_t>(a) * static_cast<std::uint32_t>(b));
}

constexpr std::array<Color, Screen::kColors> kPalette = {
    c::ink,        c::white,      c::red,        c::felt,       hex(0x3A6EA5), c::brass,
    c::wood,       hex(0x8A8178), hex(0x4A423C), hex(0xE98A7E), hex(0x8FCB8A), hex(0x9CC3E6),
    hex(0xF2DF6B), c::woodDark,   c::paperShade, c::paper,
};

/// key(): the first held button as a small number (0 = none).
std::int32_t keyCode(std::uint32_t held) {
    using namespace stubn::ui;
    static constexpr std::uint32_t kOrder[] = {kButtonLeft, kButtonRight, kButtonUp, kButtonDown,
                                               kButtonA,    kButtonB,     kButtonX,  kButtonY};
    for (std::int32_t i = 0; i < 8; ++i) {
        if (held & kOrder[i]) return i + 1;
    }
    return 0;
}

int clampColor(int i) {
    return i < 0 ? 0 : (i >= Screen::kColors ? Screen::kColors - 1 : i);
}

constexpr int kTextX = 4;
constexpr std::size_t kLogLines = 64;

}  // namespace

bool isKeyword(std::string_view word) {
    for (std::string_view k : kKeywords) {
        if (k == word) return true;
    }
    return false;
}

Diagnostic compile(std::string_view source, Program& program) {
    program = Program{};
    Compiler compiler(program);
    int lineNo = 0;
    std::size_t start = 0;
    while (start <= source.size()) {
        std::size_t end = source.find('\n', start);
        if (end == std::string_view::npos) end = source.size();
        ++lineNo;
        const Diagnostic d = compiler.compileLine(source.substr(start, end - start), lineNo);
        if (!d.ok()) {
            program = Program{};
            return d;
        }
        start = end + 1;
    }
    const Diagnostic d = compiler.finish();
    if (!d.ok()) program = Program{};
    return d;
}

// ---------------------------------------------------------------- screen

gfx::Color Screen::color(int index) {
    return kPalette[static_cast<std::size_t>(clampColor(index))];
}

Screen::Screen() : pixels_(static_cast<std::size_t>(kWidth * kHeight)) {
    clear(15);
}

void Screen::clear(int colorIndex) {
    paper_ = clampColor(colorIndex);
    std::fill(pixels_.begin(), pixels_.end(), color(paper_));
    // Dark paper gets light text, so `cls 0` still shows what is printed.
    ink_ = (paper_ == 0 || paper_ == 3 || paper_ == 4 || paper_ == 8 || paper_ == 13) ? 1 : 0;
    textY_ = 2;
}

void Screen::plot(int x, int y, int colorIndex) {
    if (x < 0 || y < 0 || x >= kWidth || y >= kHeight) return;
    pixels_[static_cast<std::size_t>(y * kWidth + x)] = color(colorIndex);
}

void Screen::rect(int x, int y, int w, int h, int colorIndex) {
    gfx::Canvas canvas(pixels_.data(), kWidth, kHeight);
    canvas.fillRect({x, y, w, h}, color(colorIndex));
}

void Screen::line(int x0, int y0, int x1, int y1, int colorIndex) {
    // Bresenham; clip the end points first so a huge line stays cheap.
    auto clampTo = [](int v, int lo, int hi) { return v < lo ? lo : (v > hi ? hi : v); };
    x0 = clampTo(x0, -1, kWidth);
    x1 = clampTo(x1, -1, kWidth);
    y0 = clampTo(y0, -1, kHeight);
    y1 = clampTo(y1, -1, kHeight);
    const int dx = x1 > x0 ? x1 - x0 : x0 - x1;
    const int dy = y1 > y0 ? y0 - y1 : y1 - y0;
    const int sx = x0 < x1 ? 1 : -1;
    const int sy = y0 < y1 ? 1 : -1;
    int err = dx + dy;
    while (true) {
        plot(x0, y0, colorIndex);
        if (x0 == x1 && y0 == y1) break;
        const int e2 = 2 * err;
        if (e2 >= dy) {
            err += dy;
            x0 += sx;
        }
        if (e2 <= dx) {
            err += dx;
            y0 += sy;
        }
    }
}

void Screen::setInk(int colorIndex) {
    ink_ = clampColor(colorIndex);
}

void Screen::newline() {
    const gfx::Font& font = gfx::fonts::stubnSans();
    textY_ += font.lineHeight;
    if (textY_ + font.lineHeight <= kHeight) return;
    // Scroll everything up by one text line.
    const int shift = font.lineHeight;
    std::memmove(pixels_.data(), pixels_.data() + shift * kWidth,
                 static_cast<std::size_t>((kHeight - shift) * kWidth) * sizeof(gfx::Color));
    std::fill(pixels_.end() - shift * kWidth, pixels_.end(), color(paper_));
    textY_ -= shift;
}

void Screen::print(std::string_view text) {
    const gfx::Font& font = gfx::fonts::stubnSans();
    if (log_.size() >= kLogLines) log_.erase(log_.begin());
    log_.emplace_back(text);
    const std::string wrapped = gfx::wrapText(font, text, kWidth - 2 * kTextX);
    gfx::Canvas canvas(pixels_.data(), kWidth, kHeight);
    std::size_t start = 0;
    while (true) {
        const std::size_t end = wrapped.find('\n', start);
        const std::string_view part =
            std::string_view(wrapped).substr(start, end == std::string::npos ? end : end - start);
        gfx::drawText(canvas, font, part, kTextX, textY_, color(ink_));
        newline();
        if (end == std::string::npos) break;
        start = end + 1;
    }
}

void Screen::blit(gfx::Canvas& canvas) const {
    for (int y = 0; y < kHeight && y < canvas.height(); ++y) {
        std::memcpy(canvas.pixels() + y * canvas.stride(), pixels_.data() + y * kWidth,
                    static_cast<std::size_t>(kWidth) * sizeof(gfx::Color));
    }
}

// ---------------------------------------------------------------- machine

Diagnostic Machine::load(std::string_view source) {
    diag_ = compile(source, program_);
    vars_.assign(program_.names.size(), 0);
    limit_.assign(program_.stmts.size(), 0);
    stepBy_.assign(program_.stmts.size(), 1);
    pc_ = 0;
    waitFrames_ = 0;
    steps_ = 0;
    random_ = 0x2545F491u;
    screen_.clear(15);
    dirty_ = true;
    state_ = diag_.ok() ? State::Running : State::Failed;
    return diag_;
}

void Machine::stop() {
    if (state_ == State::Running || state_ == State::Waiting) state_ = State::Done;
}

bool Machine::takeDirty() {
    const bool d = dirty_;
    dirty_ = false;
    return d;
}

std::int32_t Machine::variable(std::string_view name) const {
    for (std::size_t i = 0; i < program_.names.size(); ++i) {
        if (program_.names[i] == name) return vars_[i];
    }
    return 0;
}

void Machine::fail(Problem p, int line) {
    diag_ = {p, line};
    state_ = State::Failed;
}

bool Machine::eval(const Program::Expr& e, std::int32_t& out) {
    std::int32_t stack[kMaxStack];
    int sp = 0;
    for (std::uint32_t i = 0; i < e.count; ++i) {
        const Program::Op& op = program_.ops[e.start + i];
        switch (op.code) {
            case kPush:
                stack[sp++] = op.value;
                break;
            case kLoad:
                stack[sp++] = vars_[static_cast<std::size_t>(op.value)];
                break;
            case kKey:
                stack[sp++] = keyCode(keys_);
                break;
            case kNeg:
                stack[sp - 1] = wrapSub(0, stack[sp - 1]);
                break;
            case kNot:
                stack[sp - 1] = stack[sp - 1] == 0 ? 1 : 0;
                break;
            case kAbs:
                if (stack[sp - 1] < 0) stack[sp - 1] = wrapSub(0, stack[sp - 1]);
                break;
            case kRnd: {
                // xorshift32
                random_ ^= random_ << 13;
                random_ ^= random_ >> 17;
                random_ ^= random_ << 5;
                const std::int32_t n = stack[sp - 1];
                stack[sp - 1] =
                    n <= 0 ? 0 : static_cast<std::int32_t>(random_ % static_cast<std::uint32_t>(n));
                break;
            }
            default: {
                const std::int32_t b = stack[--sp];
                const std::int32_t a = stack[sp - 1];
                std::int32_t r = 0;
                switch (op.code) {
                    case kAdd:
                        r = wrapAdd(a, b);
                        break;
                    case kSub:
                        r = wrapSub(a, b);
                        break;
                    case kMul:
                        r = wrapMul(a, b);
                        break;
                    case kDiv:
                    case kMod:
                        if (b == 0) return false;
                        if (b == -1) {
                            r = op.code == kDiv ? wrapSub(0, a) : 0;  // avoids INT_MIN / -1
                        } else {
                            r = op.code == kDiv ? a / b : a % b;
                        }
                        break;
                    case kEq:
                        r = a == b;
                        break;
                    case kNe:
                        r = a != b;
                        break;
                    case kLt:
                        r = a < b;
                        break;
                    case kGt:
                        r = a > b;
                        break;
                    case kLe:
                        r = a <= b;
                        break;
                    case kGe:
                        r = a >= b;
                        break;
                    case kAnd:
                        r = (a != 0 && b != 0);
                        break;
                    case kOr:
                        r = (a != 0 || b != 0);
                        break;
                    default:
                        break;
                }
                stack[sp - 1] = r;
            }
        }
    }
    out = stack[0];
    return true;
}

Machine::State Machine::run(int budget, std::uint32_t keys) {
    keys_ = keys;
    if (state_ == State::Waiting) {
        if (--waitFrames_ > 0) return state_;
        state_ = State::Running;
    }
    const auto count = static_cast<std::int32_t>(program_.stmts.size());
    std::int32_t args[8];
    while (state_ == State::Running && budget-- > 0) {
        if (pc_ >= count) {
            state_ = State::Done;
            break;
        }
        const Program::Stmt& st = program_.stmts[static_cast<std::size_t>(pc_)];
        ++steps_;
        // Evaluate the numeric arguments up front (print evaluates its own).
        if (st.kind != kPrint) {
            bool ok = true;
            for (std::uint8_t i = 0; i < st.exprCount && i < 8; ++i) {
                ok = ok && eval(program_.exprs[st.firstExpr + i], args[i]);
            }
            if (!ok) {
                fail(Problem::DivideByZero, st.line);
                break;
            }
        }
        std::int32_t nextPc = pc_ + 1;
        switch (st.kind) {
            case kAssign:
                vars_[static_cast<std::size_t>(st.var)] = args[0];
                break;
            case kPrint: {
                std::string out;
                bool ok = true;
                for (std::uint8_t i = 0; i < st.exprCount; ++i) {
                    const Program::Expr& e = program_.exprs[st.firstExpr + i];
                    if (i > 0) out += ' ';
                    if (e.count == 0) {
                        out += program_.texts[e.start];
                    } else {
                        std::int32_t v = 0;
                        ok = ok && eval(e, v);
                        out += std::to_string(v);
                    }
                }
                if (!ok) {
                    fail(Problem::DivideByZero, st.line);
                    return state_;
                }
                screen_.print(out);
                dirty_ = true;
                break;
            }
            case kCls:
                screen_.clear(st.exprCount > 0 ? args[0] : 15);
                dirty_ = true;
                break;
            case kColor:
                screen_.setInk(args[0]);
                break;
            case kPlot:
                screen_.plot(args[0], args[1], args[2]);
                dirty_ = true;
                break;
            case kRect:
                screen_.rect(args[0], args[1], args[2], args[3], args[4]);
                dirty_ = true;
                break;
            case kLine:
                screen_.line(args[0], args[1], args[2], args[3], args[4]);
                dirty_ = true;
                break;
            case kWait:
                if (args[0] > 0) {
                    waitFrames_ = args[0];
                    state_ = State::Waiting;
                }
                break;
            case kIf:
                if (args[0] == 0) nextPc = st.jump + 1;
                break;
            case kElse:
                nextPc = st.jump + 1;
                break;
            case kEndIf:
                break;
            case kWhile:
                if (args[0] == 0) nextPc = st.jump + 1;
                break;
            case kEndLoop:
                nextPc = st.jump;
                break;
            case kFor: {
                const auto at = static_cast<std::size_t>(pc_);
                vars_[static_cast<std::size_t>(st.var)] = args[0];
                limit_[at] = args[1];
                stepBy_[at] = st.exprCount > 2 ? args[2] : 1;
                const std::int32_t s = stepBy_[at];
                if (s == 0 || (s > 0 ? args[0] > args[1] : args[0] < args[1])) nextPc = st.jump + 1;
                break;
            }
            case kEndFor: {
                const auto at = static_cast<std::size_t>(st.jump);
                std::int32_t& v = vars_[static_cast<std::size_t>(st.var)];
                const std::int32_t s = stepBy_[at];
                const std::int64_t n = static_cast<std::int64_t>(v) + s;
                if (s > 0 ? n <= limit_[at] : n >= limit_[at]) {
                    v = static_cast<std::int32_t>(n);
                    nextPc = st.jump + 1;
                }
                break;
            }
            default:
                break;
        }
        pc_ = nextPc;
        if (state_ == State::Running && pc_ >= count) state_ = State::Done;
    }
    return state_;
}

}  // namespace scode
