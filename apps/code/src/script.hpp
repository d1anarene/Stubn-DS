#pragma once

// Zirbl: the tiny programming language of Stubn Code.
//
// One statement per line, integers only, block structure with `end`:
//
//   # Kommentar
//   x = 3
//   for i = 1 to 10
//     if i % 2 = 0
//       print i, "gerade"
//     else
//       print i
//     end
//   end
//   while key() = 0      # 0: no button held
//     wait 1
//   end
//
// The compiler turns the source into a flat list of statements with
// reverse-Polish expressions; the machine runs a bounded number of steps per
// call, so a DS frame never stalls and START can always stop a program.
// No exceptions: compile and run errors are returned as values.

#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

#include "stubn/gfx/canvas.hpp"

namespace scode {

namespace gfx = stubn::gfx;

/// Error kinds; the app translates them (strings.hpp).
enum class Problem : std::uint8_t {
    None,
    Syntax,        ///< Something unexpected on the line.
    UnknownWord,   ///< A word that is no command (e.g. a typo in `prnt`).
    MissingEnd,    ///< A block (if/while/for) is never closed.
    StrayEnd,      ///< `end` or `else` without an open block.
    DivideByZero,  ///< `/` or `%` by 0.
    TooManyNames,  ///< More variables than the machine has slots.
    TooBig,        ///< Program longer than the machine can hold.
    Count,
};

struct Diagnostic {
    Problem problem = Problem::None;
    int line = 0;  ///< 1-based source line, 0 for none.
    bool ok() const { return problem == Problem::None; }
};

/// Output of a running program: a 256x192 bitmap (the top screen) with a
/// text cursor for `print`. Text scrolls the whole picture up like on a home
/// computer of the eighties.
class Screen {
public:
    static constexpr int kWidth = 256;
    static constexpr int kHeight = 192;
    static constexpr int kColors = 16;
    /// Palette for colour numbers 0..15 (see docs/apps/stubn-code.md).
    static gfx::Color color(int index);

    Screen();
    void clear(int colorIndex);
    void plot(int x, int y, int colorIndex);
    void rect(int x, int y, int w, int h, int colorIndex);
    void line(int x0, int y0, int x1, int y1, int colorIndex);
    void print(std::string_view text);
    /// Text colour for print (`color n`).
    void setInk(int colorIndex);

    void blit(gfx::Canvas& canvas) const;
    const std::vector<gfx::Color>& pixels() const { return pixels_; }
    /// Everything printed so far (most recent last, bounded), for tests.
    const std::vector<std::string>& log() const { return log_; }

private:
    void newline();
    std::vector<gfx::Color> pixels_;
    std::vector<std::string> log_;
    int textY_ = 0;
    int paper_ = 15;
    int ink_ = 0;
};

/// Compiled program.
struct Program {
    struct Op {
        std::uint8_t code;
        std::int32_t value;
    };
    struct Expr {
        std::uint32_t start = 0;  ///< First op, or string index for text.
        std::uint16_t count = 0;  ///< Ops; 0 means "text literal".
    };
    struct Stmt {
        std::uint8_t kind = 0;
        std::uint16_t line = 0;  ///< Source line, 1-based.
        std::int16_t var = -1;   ///< Assignment/for target.
        std::int32_t jump = -1;  ///< Block partner (see script.cpp).
        std::uint32_t firstExpr = 0;
        std::uint8_t exprCount = 0;
    };
    std::vector<Stmt> stmts;
    std::vector<Expr> exprs;
    std::vector<Op> ops;
    std::vector<std::string> texts;
    std::vector<std::string> names;  ///< Variable names by slot.
};

/// Compiles `source` (lines separated by '\n'). On failure `program` is
/// left empty and the diagnostic names the first problem.
Diagnostic compile(std::string_view source, Program& program);

/// Words with a meaning in Zirbl, for syntax colouring.
bool isKeyword(std::string_view word);

class Machine {
public:
    enum class State { Idle, Running, Waiting, Done, Failed };

    static constexpr int kMaxVariables = 64;
    static constexpr int kMaxLines = 999;

    /// Compiles and resets. Returns the compile diagnostic.
    Diagnostic load(std::string_view source);
    /// Runs up to `budget` statements. `keys` is the held-button mask; the
    /// program reads it with key() (0 none, 1 left, 2 right, 3 up, 4 down,
    /// 5 A, 6 B, 7 X, 8 Y). Returns the state afterwards.
    State run(int budget, std::uint32_t keys);
    void stop();

    State state() const { return state_; }
    const Diagnostic& diagnostic() const { return diag_; }
    Screen& screen() { return screen_; }
    const Screen& screen() const { return screen_; }
    /// Value of a variable by name (tests); 0 if unknown.
    std::int32_t variable(std::string_view name) const;
    /// Statements executed since load (tests, step limits).
    std::uint32_t steps() const { return steps_; }
    /// The screen changed since the last call.
    bool takeDirty();

private:
    bool eval(const Program::Expr& e, std::int32_t& out);
    void fail(Problem p, int line);

    Program program_;
    Screen screen_;
    std::vector<std::int32_t> vars_;
    std::vector<std::int32_t> limit_;   ///< Per for-statement: end value.
    std::vector<std::int32_t> stepBy_;  ///< Per for-statement: step.
    std::int32_t pc_ = 0;
    int waitFrames_ = 0;
    State state_ = State::Idle;
    Diagnostic diag_;
    std::uint32_t steps_ = 0;
    std::uint32_t random_ = 0x2545F491u;
    std::uint32_t keys_ = 0;
    bool dirty_ = false;
};

}  // namespace scode
