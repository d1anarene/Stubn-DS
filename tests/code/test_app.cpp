// Stubn Code app: editing with touch and buttons, running, menu, saving and
// translated strings.

#include <cstdio>
#include <string>
#include <vector>

#include "app.hpp"
#include "examples.hpp"
#include "help.hpp"
#include "stubn/gfx/font.hpp"
#include "stubn/gfx/utf8.hpp"
#include "stubn/ui/widgets.hpp"
#include "test.hpp"

using namespace scode;
namespace ui = stubn::ui;

namespace {

struct Harness {
    App app;
    ui::InputTracker tracker;
    std::vector<gfx::Color> top = std::vector<gfx::Color>(256 * 192);
    std::vector<gfx::Color> bottom = std::vector<gfx::Color>(256 * 192);
    gfx::Canvas topCanvas{top.data(), 256, 192};
    gfx::Canvas bottomCanvas{bottom.data(), 256, 192};

    explicit Harness(std::string dir = {}) : app(std::move(dir)) {}

    void frame(std::uint32_t held = 0, bool touching = false, gfx::Point at = {}) {
        const Redraw r = app.update(tracker.next(held, touching, at));
        app.draw(topCanvas, bottomCanvas, r);
    }
    void press(std::uint32_t button) {
        frame(button);
        frame();
    }
    void tap(gfx::Rect r) {
        frame(0, true, r.center());
        frame(0, false, r.center());
    }
    void frames(int n, std::uint32_t held = 0) {
        for (int i = 0; i < n; ++i) frame(held);
    }
};

CodeKeys keyboard() {
    return CodeKeys(App::keyboardArea());
}

}  // namespace

TEST(starts_with_the_hello_example) {
    Harness h;
    CHECK_EQ(h.app.screen(), App::Screen::Edit);
    CHECK_EQ(h.app.buffer().text(), exampleSource(0, Language::German));
}

TEST(typing_a_program_by_touch_and_running_it) {
    Harness h;
    h.app.buffer().setText("");
    const CodeKeys k = keyboard();
    // "x=2*3" then Enter, "print x"
    h.tap(k.keyRect(3, 1));   // x
    h.tap(k.keyRect(1, 10));  // =
    h.tap(k.keyRect(0, 1));   // 2
    h.tap(k.keyRect(3, 9));   // *
    h.tap(k.keyRect(0, 2));   // 3
    h.tap(k.keyRect(4, 2));   // enter
    for (gfx::Point p : {gfx::Point{9, 1}, {3, 1}, {7, 1}, {5, 3}, {4, 1}})
        h.tap(k.keyRect(p.y, p.x));
    h.tap(k.keyRect(4, 1));  // space
    h.tap(k.keyRect(3, 1));  // x
    CHECK_EQ(h.app.buffer().text(), std::string("x=2*3\nprint x"));
    h.tap(App::runButton());
    CHECK_EQ(h.app.screen(), App::Screen::Run);
    h.frames(2);
    CHECK_EQ(h.app.machine().state(), Machine::State::Done);
    CHECK(!h.app.machine().screen().log().empty() &&
          h.app.machine().screen().log().back() == std::string("6"));
    h.tap(App::backButton());
    CHECK_EQ(h.app.screen(), App::Screen::Edit);
}

TEST(buttons_alone_can_edit_and_run) {
    Harness h;
    h.app.buffer().setText("");
    // Focus starts on "q"; up to the digit row, right to "1"... type "7".
    h.press(ui::kButtonUp);
    for (int i = 0; i < 6; ++i) h.press(ui::kButtonRight);
    h.press(ui::kButtonA);
    CHECK_EQ(h.app.buffer().text(), std::string("7"));
    h.press(ui::kButtonY);  // newline
    h.press(ui::kButtonA);
    CHECK_EQ(h.app.buffer().text(), std::string("7\n7"));
    h.press(ui::kButtonB);  // delete
    h.press(ui::kButtonB);  // join lines
    CHECK_EQ(h.app.buffer().text(), std::string("7"));
    // L + D-pad moves the text cursor instead of the key focus.
    h.frame(ui::kButtonL);
    h.frame(ui::kButtonL | ui::kButtonLeft);
    h.frame();
    CHECK_EQ(h.app.buffer().column(), 0);
    // X toggles shift: the digit row becomes symbols.
    h.press(ui::kButtonX);
    h.press(ui::kButtonA);
    CHECK_EQ(h.app.buffer().text(), std::string(".7"));  // shifted "7" key is "."
    h.press(ui::kButtonStart);
    CHECK_EQ(h.app.screen(), App::Screen::Edit);  // ".7" is no program
    CHECK_EQ(h.app.lastProblem().problem, Problem::Syntax);
}

TEST(compile_error_stays_in_editor_on_the_line) {
    Harness h;
    h.app.buffer().setText("x = 1\n\nprnt x\n");
    h.press(ui::kButtonStart);
    CHECK_EQ(h.app.screen(), App::Screen::Edit);
    CHECK_EQ(h.app.lastProblem().line, 3);
    CHECK_EQ(h.app.buffer().row(), 2);
    h.press(ui::kButtonA);  // any edit clears the mark
    CHECK(h.app.lastProblem().ok());
}

TEST(stop_a_running_program_and_run_again) {
    Harness h;
    h.app.buffer().setText("while 1\n  wait 1\nend");
    h.press(ui::kButtonStart);
    h.frames(5);
    CHECK_EQ(h.app.machine().state(), Machine::State::Waiting);
    h.tap(App::stopButton());
    CHECK_EQ(h.app.machine().state(), Machine::State::Done);
    h.press(ui::kButtonA);  // again
    CHECK_EQ(h.app.screen(), App::Screen::Run);
    h.frames(3);
    h.press(ui::kButtonStart);  // stop
    h.press(ui::kButtonStart);  // back to the editor
    CHECK_EQ(h.app.screen(), App::Screen::Edit);
}

TEST(runtime_error_goes_back_to_the_line) {
    Harness h;
    h.app.buffer().setText("a = 0\nprint 1 / a");
    h.press(ui::kButtonStart);
    h.frames(2);
    CHECK_EQ(h.app.machine().state(), Machine::State::Failed);
    h.press(ui::kButtonB);
    CHECK_EQ(h.app.screen(), App::Screen::Edit);
    CHECK_EQ(h.app.lastProblem().problem, Problem::DivideByZero);
    CHECK_EQ(h.app.buffer().row(), 1);
}

TEST(program_reads_buttons) {
    Harness h;
    h.app.buffer().setText("k = 0\nwhile k = 0\n  k = key()\nend\nprint k");
    h.press(ui::kButtonStart);
    h.frames(3);
    CHECK_EQ(h.app.machine().state(), Machine::State::Running);
    h.frame(ui::kButtonDown);
    CHECK_EQ(h.app.machine().state(), Machine::State::Done);
    CHECK(!h.app.machine().screen().log().empty() &&
          h.app.machine().screen().log().back() == std::string("4"));
}

TEST(menu_loads_examples_undo_and_language) {
    Harness h;
    h.app.buffer().setText("mein programm");
    h.tap(App::menuButton());
    CHECK_EQ(h.app.screen(), App::Screen::Menu);
    h.tap(App::menuItem(3));  // Berge
    CHECK_EQ(h.app.screen(), App::Screen::Edit);
    CHECK_EQ(h.app.buffer().text(), exampleSource(3, Language::German));
    h.press(ui::kButtonSelect);
    h.tap(App::menuItem(7));  // undo
    CHECK_EQ(h.app.buffer().text(), std::string("mein programm"));
    h.press(ui::kButtonSelect);
    // Buttons: the focus is still on "Rückgängig" (7); left is "Neu" (6).
    h.press(ui::kButtonLeft);
    h.press(ui::kButtonA);
    CHECK_EQ(h.app.buffer().text(), std::string());
    h.press(ui::kButtonSelect);
    h.tap(App::menuItem(8));
    CHECK_EQ(h.app.language(), Language::Italian);
    CHECK_EQ(h.app.screen(), App::Screen::Menu);
    h.press(ui::kButtonB);
    CHECK_EQ(h.app.screen(), App::Screen::Edit);
}

TEST(program_and_language_are_saved) {
    const std::string dir = "code_test_data";
    std::remove((dir + "/program.zb").c_str());
    std::remove((dir + "/settings.dat").c_str());
    {
        Harness h(dir);
        h.app.buffer().setText("print 42");
        h.press(ui::kButtonStart);  // running saves first
        h.press(ui::kButtonB);
        h.press(ui::kButtonSelect);
        h.tap(App::menuItem(8));  // language: Italiano
    }
    {
        Harness h(dir);
        CHECK_EQ(h.app.buffer().text(), std::string("print 42"));
        CHECK_EQ(h.app.language(), Language::Italian);
    }
    // Edits are saved a few seconds later even without running.
    {
        Harness h(dir);
        h.press(ui::kButtonA);
        h.frames(400);
    }
    {
        Harness h(dir);
        CHECK(h.app.buffer().text() != std::string("print 42"));
    }
    std::remove((dir + "/program.zb").c_str());
    std::remove((dir + "/settings.dat").c_str());
    std::remove(dir.c_str());
}

TEST(help_opens_from_toolbar_and_menu_and_loads_examples) {
    Harness h;
    h.app.buffer().setText("mein programm");
    h.tap(App::helpButton());
    CHECK_EQ(h.app.screen(), App::Screen::Help);
    CHECK_EQ(h.app.helpPage(), 0);
    h.press(ui::kButtonR);  // next chapter
    h.press(ui::kButtonR);
    CHECK_EQ(h.app.helpPage(), 2);
    h.press(ui::kButtonL);
    CHECK_EQ(h.app.helpPage(), 1);
    h.tap(App::helpChapter(4));
    CHECK_EQ(h.app.helpPage(), 4);
    h.tap(App::helpTry());
    CHECK_EQ(h.app.screen(), App::Screen::Edit);
    CHECK_EQ(h.app.buffer().text(), std::string(helpCode(4)));
    // Buttons only: SELECT, up from the first item reaches "Hilfe".
    h.press(ui::kButtonSelect);
    h.tap(App::menuItem(App::kMenuHelp));
    CHECK_EQ(h.app.screen(), App::Screen::Help);
    CHECK_EQ(h.app.helpPage(), 4);  // remembers the chapter
    h.press(ui::kButtonDown);       // chapter 6
    CHECK_EQ(h.app.helpPage(), 6);
    h.press(ui::kButtonA);  // A on a chapter: try its example
    CHECK_EQ(h.app.screen(), App::Screen::Edit);
    h.press(ui::kButtonSelect);
    h.press(ui::kButtonDown);  // from "Hilfe" (tapped before) down wraps to "Hallo Welt"
    h.press(ui::kButtonUp);    // and up wraps back to "Hilfe"
    h.press(ui::kButtonA);
    CHECK_EQ(h.app.screen(), App::Screen::Help);
    h.press(ui::kButtonB);
    CHECK_EQ(h.app.screen(), App::Screen::Edit);
    // Undo brings the own program back.
    h.press(ui::kButtonSelect);
    h.tap(App::menuItem(7));
    h.press(ui::kButtonSelect);
    h.tap(App::menuItem(7));
    CHECK(h.app.buffer().text() != std::string("mein programm"));
}

TEST(help_examples_run_and_pages_fit) {
    const auto& font = gfx::fonts::stubnSans();
    for (int p = 0; p < kHelpPages; ++p) {
        Machine m;
        const Diagnostic d = m.load(helpCode(p));
        if (p == kHelpMistakesPage) {
            CHECK_EQ(d.problem, Problem::MissingEnd);
            continue;
        }
        CHECK(d.ok());
        for (int f = 0; f < 30; ++f) m.run(3000, 0);
        CHECK(m.state() != Machine::State::Failed);
        TextBuffer b;
        b.setText(helpCode(p));
        CHECK_EQ(b.text(), std::string(helpCode(p)));  // lines fit the editor
    }
    for (int l = 0; l < static_cast<int>(Language::Count); ++l) {
        const Language lang = static_cast<Language>(l);
        for (int p = 0; p < kHelpPages; ++p) {
            for (std::string_view s : {helpTitle(lang, p), helpBody(lang, p)}) {
                for (std::size_t pos = 0; pos < s.size();) {
                    const char32_t cp = gfx::decodeUtf8(s, pos);
                    CHECK(cp == U' ' || font.find(cp) != nullptr);
                }
            }
            CHECK(gfx::measureText(font, helpTitle(lang, p)) <= App::helpChapter(0).w - 8);
            // Body above the code box (drawn from y 18, 12 px per line).
            const std::string_view code = helpCode(p);
            const int codeLines = gfx::countLines(code) - 1;
            const int boxTop = 192 - 4 - codeLines * 12 - 6;
            const int bodyLines = gfx::countLines(gfx::wrapText(font, helpBody(lang, p), 248));
            if (18 + bodyLines * 12 > boxTop - 2) {
                std::printf("  page %d lang %d: %d body lines, box at %d\n", p, l, bodyLines,
                            boxTop);
            }
            CHECK(18 + bodyLines * 12 <= boxTop - 2);
        }
        CHECK(gfx::measureText(font, tr(lang, Text::TryIt)) <= App::helpTry().w - 8);
        CHECK(gfx::measureText(font, tr(lang, Text::Help)) <= App::helpButton().w - 8);
    }
}

TEST(strings_have_glyphs_and_fit) {
    const auto& font = gfx::fonts::stubnSans();
    std::vector<gfx::Color> px(256 * 192);
    gfx::Canvas scratch(px.data(), 256, 192);
    for (int l = 0; l < static_cast<int>(Language::Count); ++l) {
        const Language lang = static_cast<Language>(l);
        for (int t = 0; t < static_cast<int>(Text::Count); ++t) {
            const std::string_view s = tr(lang, static_cast<Text>(t));
            CHECK(!s.empty());
            for (std::size_t pos = 0; pos < s.size();) {
                const char32_t cp = gfx::decodeUtf8(s, pos);
                CHECK(cp == U' ' || font.find(cp) != nullptr);
            }
        }
        for (int p = 1; p < static_cast<int>(Problem::Count); ++p) {
            const std::string msg = std::string(tr(lang, Text::ErrorInLine)) + " 400: " +
                                    std::string(problemText(lang, static_cast<Problem>(p)));
            CHECK(gfx::measureText(font, msg) <= 248);
        }
        CHECK(gfx::measureText(font, tr(lang, Text::Run)) <= App::runButton().w - 8);
        CHECK(gfx::measureText(font, tr(lang, Text::Menu)) <= App::menuButton().w - 8);
        CHECK(gfx::measureText(font, tr(lang, Text::Again)) <= App::againButton().w - 8);
        CHECK(gfx::measureText(font, tr(lang, Text::Back)) <= App::backButton().w - 8);
        for (Text t : {Text::New, Text::Undo, Text::LanguageName}) {
            CHECK(gfx::measureText(font, tr(lang, t)) <= App::menuItem(0).w - 8);
        }
        for (int i = 0; i < kExamples; ++i) {
            CHECK(gfx::measureText(font, tr(lang, exampleName(i))) <= App::menuItem(0).w - 8);
            // Example programs fit the editor's lines.
            TextBuffer b;
            const std::string src = exampleSource(i, lang);
            b.setText(src);
            CHECK_EQ(b.text(), src);
        }
        // The hint line under the code.
        int x = 4;
        x = ui::drawButtonHint(scratch, x, 0, "A", tr(lang, Text::HintKey), 0, 0, 0);
        x = ui::drawButtonHint(scratch, x + 6, 0, "B", tr(lang, Text::HintDelete), 0, 0, 0);
        x = ui::drawButtonHint(scratch, x + 6, 0, "Y", tr(lang, Text::HintLine), 0, 0, 0);
        x = ui::drawButtonHint(scratch, x + 6, 0, "L", tr(lang, Text::HintCursor), 0, 0, 0);
        CHECK(x <= 254);
    }
}

TEST_MAIN()
