// Zirbl: the tiny language of Stubn Code.

#include <climits>
#include <fstream>
#include <sstream>
#include <string>

#include "examples.hpp"
#include "script.hpp"
#include "stubn/ui/input.hpp"
#include "test.hpp"

using namespace scode;

namespace {

/// Runs `src` to the end (or a step limit) and returns the machine.
Machine& run(Machine& m, const std::string& src, std::uint32_t keys = 0, int frames = 50) {
    m.load(src);
    for (int i = 0; i < frames; ++i) {
        const Machine::State s = m.run(10000, keys);
        if (s == Machine::State::Done || s == Machine::State::Failed) break;
    }
    return m;
}

}  // namespace

TEST(arithmetic_and_precedence) {
    Machine m;
    run(m,
        "a = 1 + 2 * 3\nb = (1 + 2) * 3\nc = 17 % 5 - 7 / 2\nd = -a + abs(-4)\ne = not 0 and 3 > "
        "2");
    CHECK_EQ(m.state(), Machine::State::Done);
    CHECK_EQ(m.variable("a"), 7);
    CHECK_EQ(m.variable("b"), 9);
    CHECK_EQ(m.variable("c"), -1);
    CHECK_EQ(m.variable("d"), -3);
    CHECK_EQ(m.variable("e"), 1);
}

TEST(comparisons) {
    Machine m;
    run(m, "a = 2 = 2\nb = 2 <> 2\nc = 2 == 2\nd = 1 != 2\ne = 3 <= 3\nf = 3 >= 4\ng = 1 < 2 or 0");
    CHECK_EQ(m.variable("a"), 1);
    CHECK_EQ(m.variable("b"), 0);
    CHECK_EQ(m.variable("c"), 1);
    CHECK_EQ(m.variable("d"), 1);
    CHECK_EQ(m.variable("e"), 1);
    CHECK_EQ(m.variable("f"), 0);
    CHECK_EQ(m.variable("g"), 1);
}

TEST(if_else_while_for) {
    Machine m;
    run(m,
        "s = 0\n"
        "for i = 1 to 10\n"
        "  if i % 2 = 0\n"
        "    s = s + i\n"
        "  else\n"
        "    s = s - 1\n"
        "  end\n"
        "end\n"
        "n = 0\n"
        "while n < 5\n"
        "  n = n + 1\n"
        "end\n"
        "d = 0\n"
        "for j = 10 to 1 step -3\n"
        "  d = d + 1\n"
        "end\n"
        "z = 0\n"
        "for k = 5 to 1\n"
        "  z = 1\n"
        "end\n");
    CHECK_EQ(m.state(), Machine::State::Done);
    CHECK_EQ(m.variable("s"), 30 - 5);
    CHECK_EQ(m.variable("n"), 5);
    CHECK_EQ(m.variable("d"), 4);  // 10, 7, 4, 1
    CHECK_EQ(m.variable("z"), 0);  // empty range
}

TEST(print_writes_lines) {
    Machine m;
    run(m, "x = 6\nprint \"x =\", x * 7\nprint\n# just a comment\nprint \"ä\"");
    CHECK_EQ(m.screen().log().size(), 3u);
    CHECK_EQ(m.screen().log()[0], std::string("x = 42"));
    CHECK_EQ(m.screen().log()[2], std::string("ä"));
}

TEST(compile_errors_name_the_line) {
    Machine m;
    CHECK_EQ(m.load("x = 1\nprnt x").problem, Problem::UnknownWord);
    CHECK_EQ(m.diagnostic().line, 2);
    CHECK_EQ(m.state(), Machine::State::Failed);
    CHECK_EQ(m.load("x = (1 + 2").problem, Problem::Syntax);
    CHECK_EQ(m.load("print \"open").problem, Problem::Syntax);
    CHECK_EQ(m.load("x = 3y").problem, Problem::Syntax);
    CHECK_EQ(m.load("plot 1, 2").problem, Problem::Syntax);
    const Diagnostic open = m.load("x = 1\nwhile x < 3\n  x = x + 1\n");
    CHECK_EQ(open.problem, Problem::MissingEnd);
    CHECK_EQ(open.line, 2);
    CHECK_EQ(m.load("end").problem, Problem::StrayEnd);
    CHECK_EQ(m.load("while 1\nelse\nend").problem, Problem::StrayEnd);
    CHECK_EQ(m.load("if = 3").problem, Problem::Syntax);
    CHECK_EQ(m.load("x = 99999999999").problem, Problem::Syntax);
    CHECK_EQ(m.load("x = 1 $ 2").problem, Problem::Syntax);
}

TEST(run_errors_and_overflow_are_safe) {
    Machine m;
    run(m, "a = 1\nb = 0\nc = a / b");
    CHECK_EQ(m.state(), Machine::State::Failed);
    CHECK_EQ(m.diagnostic().problem, Problem::DivideByZero);
    CHECK_EQ(m.diagnostic().line, 3);
    run(m, "print 5 % 0");
    CHECK_EQ(m.diagnostic().problem, Problem::DivideByZero);
    // Wraps instead of undefined behaviour (the tests run with UBSan).
    run(m, "a = 2147483647 + 1\nb = 0 - 2147483647 - 1\nc = b / -1\nd = b * b\ne = abs(b)\nf = -b");
    CHECK_EQ(m.state(), Machine::State::Done);
    CHECK_EQ(m.variable("a"), INT_MIN);
    CHECK_EQ(m.variable("c"), INT_MIN);
}

TEST(too_many_variables) {
    std::string src;
    for (int i = 0; i <= Machine::kMaxVariables; ++i) src += "v" + std::to_string(i) + " = 1\n";
    Machine m;
    const Diagnostic d = m.load(src);
    CHECK_EQ(d.problem, Problem::TooManyNames);
    CHECK_EQ(d.line, Machine::kMaxVariables + 1);
}

TEST(deep_expressions_are_rejected_not_overflowed) {
    std::string e = "1";
    for (int i = 0; i < 40; ++i) e = "(" + e + " + 1)";
    Machine m;
    CHECK(m.load("x = " + e).ok());  // left operands are pushed one at a time
    std::string deep = "1";
    for (int i = 0; i < 40; ++i) deep += " + (1";
    for (int i = 0; i < 40; ++i) deep += ")";
    CHECK_EQ(m.load("x = " + deep).problem, Problem::TooBig);
}

TEST(endless_loops_yield_and_can_stop) {
    Machine m;
    m.load("x = 0\nwhile 1\n  x = x + 1\nend");
    CHECK_EQ(m.run(1000, 0), Machine::State::Running);
    CHECK_EQ(m.steps(), 1000u);
    m.stop();
    CHECK_EQ(m.state(), Machine::State::Done);
}

TEST(wait_pauses_for_frames) {
    Machine m;
    m.load("wait 3\nx = 1");
    CHECK_EQ(m.run(100, 0), Machine::State::Waiting);
    CHECK_EQ(m.run(100, 0), Machine::State::Waiting);
    CHECK_EQ(m.run(100, 0), Machine::State::Waiting);
    CHECK_EQ(m.run(100, 0), Machine::State::Done);
    CHECK_EQ(m.variable("x"), 1);
}

TEST(key_reads_buttons) {
    Machine m;
    run(m, "k = key()", 0);
    CHECK_EQ(m.variable("k"), 0);
    run(m, "k = key()", stubn::ui::kButtonLeft);
    CHECK_EQ(m.variable("k"), 1);
    run(m, "k = key()", stubn::ui::kButtonA);
    CHECK_EQ(m.variable("k"), 5);
    run(m, "k = key()", stubn::ui::kButtonY);
    CHECK_EQ(m.variable("k"), 8);
}

TEST(graphics_draw_into_the_screen) {
    Machine m;
    run(m,
        "cls 0\nplot 10, 10, 2\nrect 20, 20, 5, 5, 3\nline 0, 100, 255, 100, 5\nplot -5, 999, 1");
    const auto& px = m.screen().pixels();
    CHECK_EQ(px[0], Screen::color(0));
    CHECK_EQ(px[10 * 256 + 10], Screen::color(2));
    CHECK_EQ(px[22 * 256 + 22], Screen::color(3));
    CHECK_EQ(px[100 * 256 + 128], Screen::color(5));
    CHECK_EQ(px[100 * 256 + 255], Screen::color(5));
    CHECK(m.takeDirty());
    CHECK(!m.takeDirty());
}

TEST(rnd_stays_in_range_and_repeats_per_run) {
    Machine m;
    run(m,
        "ok = 1\nfor i = 1 to 500\n  r = rnd(6)\n  if r < 0 or r > 5\n    ok = 0\n  end\nend\nz = "
        "rnd(0)");
    CHECK_EQ(m.variable("ok"), 1);
    CHECK_EQ(m.variable("z"), 0);
    run(m, "a = rnd(1000)");
    const int first = m.variable("a");
    run(m, "a = rnd(1000)");
    CHECK_EQ(m.variable("a"), first);
}

TEST(examples_compile_and_run) {
    for (int lang = 0; lang < static_cast<int>(Language::Count); ++lang) {
        for (int i = 0; i < kExamples; ++i) {
            Machine m;
            const Diagnostic d = m.load(exampleSource(i, static_cast<Language>(lang)));
            CHECK(d.ok());
            for (int f = 0; f < 30; ++f) m.run(3000, 0);
            CHECK(m.state() != Machine::State::Failed);
        }
    }
}

TEST(language_reference_examples_run) {
    // Every code block in docs/apps/zirbl.md except the grammar must compile
    // and run without an error, so the reference cannot drift from the
    // interpreter.
    std::ifstream file(std::string(STUBN_SOURCE_DIR) + "/docs/apps/zirbl.md");
    CHECK(file.good());
    std::stringstream all;
    all << file.rdbuf();
    const std::string doc = all.str();
    int blocks = 0;
    std::size_t pos = 0;
    while ((pos = doc.find("```\n", pos)) != std::string::npos) {
        const std::size_t start = pos + 4;
        const std::size_t end = doc.find("```", start);
        if (end == std::string::npos) break;
        const std::string code = doc.substr(start, end - start);
        pos = end + 4;
        if (code.find("program    =") != std::string::npos) continue;  // grammar
        if (code.find("condition") != std::string::npos) continue;     // block templates
        Machine m;
        const Diagnostic d = m.load(code);
        if (!d.ok()) std::printf("  doc block fails at line %d:\n%s\n", d.line, code.c_str());
        CHECK(d.ok());
        for (int f = 0; f < 60; ++f) m.run(3000, stubn::ui::kButtonA);
        CHECK(m.state() != Machine::State::Failed);
        ++blocks;
    }
    CHECK(blocks >= 6);
}

TEST(division_rounds_toward_zero) {
    Machine m;
    run(m, "a = -7 / 2\nb = -7 % 3\nc = 7 % 3\nx = 3\nif x > 2 then\n  d = 1\nend");
    CHECK_EQ(m.variable("a"), -3);
    CHECK_EQ(m.variable("b"), -1);
    CHECK_EQ(m.variable("c"), 1);
    CHECK_EQ(m.variable("d"), 1);
}

TEST_MAIN()
