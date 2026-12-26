#include "app.hpp"

#include <array>

#include "examples.hpp"
#include "help.hpp"
#include "stubn/gfx/font.hpp"
#include "stubn/storage/file.hpp"
#include "stubn/ui/theme.hpp"
#include "stubn/ui/widgets.hpp"

namespace scode {

namespace {

namespace c = stubn::ui::tokens::color;
namespace ui = stubn::ui;
using gfx::Canvas;
using gfx::Rect;
using ui::ButtonState;
using ui::PillVariant;

constexpr int kW = gfx::kScreenWidth;
constexpr int kH = gfx::kScreenHeight;
constexpr int kCell = 6;     ///< Monospace cell width of the code view.
constexpr int kGutter = 22;  ///< Line numbers.
constexpr int kCodeTop = 16;
constexpr int kRowHeight = 12;
constexpr int kAutosaveFrames = 300;
constexpr int kBlinkFrames = 32;

namespace e = stubn::ui::tokens::evening;
/// Background of the line with the last error.
constexpr gfx::Color kLineBand = gfx::mix(e::night, e::alert, 30);

const gfx::Font& font() {
    return gfx::fonts::stubnSans();
}

bool contains(const Rect& r, gfx::Point p) {
    return p.x >= r.x && p.x < r.right() && p.y >= r.y && p.y < r.bottom();
}

bool wordChar(char ch) {
    return (ch >= 'a' && ch <= 'z') || (ch >= 'A' && ch <= 'Z') || (ch >= '0' && ch <= '9') ||
           ch == '_';
}

/// Draws one line of code in monospace cells with syntax colours.
void drawCodeLine(Canvas& cv, std::string_view line, int x, int y) {
    const gfx::Font& f = font();
    bool inText = false;
    bool comment = false;
    int col = 0;
    std::size_t i = 0;
    while (i < line.size()) {
        // Colour of the token starting here.
        gfx::Color color = e::text;
        std::size_t len = 1;
        const char ch = line[i];
        if (comment) {
            color = e::muted;
        } else if (inText || ch == '"') {
            color = e::mint;
            if (ch == '"') inText = !inText;
        } else if (ch == '#') {
            comment = true;
            color = e::muted;
        } else if (wordChar(ch)) {
            while (i + len < line.size() && wordChar(line[i + len])) ++len;
            const std::string_view word = line.substr(i, len);
            if (ch >= '0' && ch <= '9') {
                color = e::lamp;
            } else if (isKeyword(word)) {
                color = e::sky;
            }
        }
        // Draw `len` characters (UTF-8 aware) of that colour.
        for (std::size_t k = 0; k < len && i < line.size(); ++k) {
            std::size_t n = 1;
            while (i + n < line.size() && (static_cast<unsigned char>(line[i + n]) & 0xC0) == 0x80)
                ++n;
            const std::string_view glyph = line.substr(i, n);
            const int gw = gfx::measureText(f, glyph);
            gfx::drawText(cv, f, glyph, x + col * kCell + (kCell - 1 - gw + 1) / 2, y, color);
            ++col;
            i += n;
        }
    }
}

}  // namespace

App::App(std::string dataDir) : dataDir_(std::move(dataDir)) {
    std::string source;
    if (!dataDir_.empty()) {
        const std::vector<std::uint8_t> s = stubn::storage::readFile(settingsPath());
        if (s.size() == 7 && s[0] == 'S' && s[1] == 'C' && s[2] == 'D' && s[3] == 1 &&
            stubn::storage::checksum16(std::span(s).subspan(0, 5)) ==
                static_cast<std::uint16_t>(s[5] | (s[6] << 8)) &&
            s[4] < static_cast<std::uint8_t>(Language::Count)) {
            lang_ = static_cast<Language>(s[4]);
        }
        const std::vector<std::uint8_t> p = stubn::storage::readFile(programPath());
        source.assign(p.begin(), p.end());
    }
    if (source.empty()) source = exampleSource(0, lang_);
    buffer_.setText(source);
}

std::string App::programPath() const {
    return dataDir_ + "/program.zb";
}
std::string App::settingsPath() const {
    return dataDir_ + "/settings.dat";
}

void App::saveSettings() const {
    if (dataDir_.empty()) return;
    std::vector<std::uint8_t> out{'S', 'C', 'D', 1, static_cast<std::uint8_t>(lang_)};
    const std::uint16_t sum = stubn::storage::checksum16(out);
    out.push_back(static_cast<std::uint8_t>(sum));
    out.push_back(static_cast<std::uint8_t>(sum >> 8));
    stubn::storage::writeFile(settingsPath(), out);
}

void App::saveNow() {
    unsaved_ = 0;
    if (dataDir_.empty()) return;
    const std::string text = buffer_.text();
    stubn::storage::writeFile(
        programPath(), std::span(reinterpret_cast<const std::uint8_t*>(text.data()), text.size()));
}

Rect App::menuItem(int i) {
    if (i == kMenuHelp) return {4, 30 + 5 * 27, 248, 26};
    return {i % 2 == 0 ? 4 : 130, 30 + (i / 2) * 27, 122, 26};
}

void App::openHelp() {
    saveNow();
    helpFocus_ = helpPage_;
    screen_ = Screen::Help;
}

void App::edited() {
    if (unsaved_ == 0) unsaved_ = 1;
    problem_ = {};
    cursorOn_ = true;
    tick_ = 0;
    keepCursorVisible();
}

void App::keepCursorVisible() {
    const int row = buffer_.row();
    if (row < scroll_) scroll_ = row;
    if (row >= scroll_ + kCodeRows) scroll_ = row - kCodeRows + 1;
}

void App::loadSource(const std::string& source, bool keepUndo) {
    if (keepUndo) undo_ = buffer_.text();
    buffer_.setText(source);
    scroll_ = 0;
    problem_ = {};
    saveNow();
}

void App::startProgram() {
    saveNow();
    machine_.load(buffer_.text());
    if (machine_.state() == Machine::State::Failed) {
        // Compile error: stay in the editor, cursor on the line.
        problem_ = machine_.diagnostic();
        buffer_.moveTo(problem_.line - 1, 0);
        buffer_.end();
        keepCursorVisible();
        screen_ = Screen::Edit;
        return;
    }
    problem_ = {};
    stopped_ = false;
    screen_ = Screen::Run;
}

Redraw App::update(const ui::InputFrame& in) {
    ++tick_;
    switch (screen_) {
        case Screen::Edit:
            return updateEdit(in);
        case Screen::Run:
            return updateRun(in);
        case Screen::Menu:
            return updateMenu(in);
        case Screen::Help:
            return updateHelp(in);
    }
    return {};
}

Redraw App::applyKey(const CodeKeys::Result& key) {
    Redraw r;
    r.bottom = key.redraw;
    bool changed = true;
    switch (key.action) {
        case CodeKeys::Action::None:
            changed = false;
            break;
        case CodeKeys::Action::Type:
            buffer_.insert(key.text);
            if (keys_.shifted()) keys_.typed();
            break;
        case CodeKeys::Action::Shift:
            keys_.setShift(!keys_.shifted());
            changed = false;
            break;
        case CodeKeys::Action::Space:
            buffer_.insert(" ");
            break;
        case CodeKeys::Action::Enter:
            buffer_.newline();
            break;
        case CodeKeys::Action::Delete:
            buffer_.backspace();
            break;
        case CodeKeys::Action::Left:
            buffer_.left();
            break;
        case CodeKeys::Action::Right:
            buffer_.right();
            break;
        case CodeKeys::Action::Up:
            buffer_.up();
            break;
        case CodeKeys::Action::Down:
            buffer_.down();
            break;
    }
    if (changed) {
        const bool moveOnly =
            key.action == CodeKeys::Action::Left || key.action == CodeKeys::Action::Right ||
            key.action == CodeKeys::Action::Up || key.action == CodeKeys::Action::Down;
        if (moveOnly) {
            cursorOn_ = true;
            tick_ = 0;
            keepCursorVisible();
        } else {
            edited();
        }
        r.top = true;
    }
    return r;
}

Redraw App::updateEdit(const ui::InputFrame& in) {
    Redraw r;
    if (unsaved_ > 0 && ++unsaved_ > kAutosaveFrames) saveNow();
    if (tick_ % kBlinkFrames == 0) {
        cursorOn_ = !cursorOn_;
        r.top = true;
    }
    if (in.isPressed(ui::kButtonStart)) {
        startProgram();
        return {true, true};
    }
    if (in.isPressed(ui::kButtonSelect)) {
        saveNow();
        screen_ = Screen::Menu;
        return {true, true};
    }
    if (in.touchPressed) {
        if (contains(runButton(), in.touch)) {
            startProgram();
            return {true, true};
        }
        if (contains(menuButton(), in.touch)) {
            saveNow();
            screen_ = Screen::Menu;
            return {true, true};
        }
        if (contains(helpButton(), in.touch)) {
            openHelp();
            return {true, true};
        }
    }
    // L or R held: the D-pad moves the text cursor instead of the key focus.
    const bool cursorMode = in.isHeld(ui::kButtonL | ui::kButtonR);
    if (cursorMode) {
        CodeKeys::Result move;
        if (in.isRepeated(ui::kButtonLeft)) move.action = CodeKeys::Action::Left;
        if (in.isRepeated(ui::kButtonRight)) move.action = CodeKeys::Action::Right;
        if (in.isRepeated(ui::kButtonUp)) move.action = CodeKeys::Action::Up;
        if (in.isRepeated(ui::kButtonDown)) move.action = CodeKeys::Action::Down;
        const Redraw m = applyKey(move);
        r.top |= m.top;
    }
    const Redraw k = applyKey(keys_.update(in, !cursorMode));
    r.top |= k.top;
    r.bottom |= k.bottom;
    CodeKeys::Result shortcut;
    if (in.isRepeated(ui::kButtonB)) shortcut.action = CodeKeys::Action::Delete;
    if (in.isRepeated(ui::kButtonY)) shortcut.action = CodeKeys::Action::Enter;
    if (in.isPressed(ui::kButtonX)) shortcut.action = CodeKeys::Action::Shift;
    shortcut.redraw = shortcut.action != CodeKeys::Action::None;
    const Redraw s = applyKey(shortcut);
    r.top |= s.top;
    r.bottom |= s.bottom;
    return r;
}

Redraw App::updateRun(const ui::InputFrame& in) {
    Redraw r;
    const Machine::State before = machine_.state();
    const bool active = before == Machine::State::Running || before == Machine::State::Waiting;
    if (active) {
        if (in.isPressed(ui::kButtonStart) ||
            (in.touchPressed && contains(stopButton(), in.touch))) {
            machine_.stop();
            stopped_ = true;
        } else {
            machine_.run(kStepsPerFrame, in.held);
        }
    } else {
        const bool back = in.isPressed(ui::kButtonStart | ui::kButtonB) ||
                          (in.touchPressed && contains(backButton(), in.touch));
        const bool again =
            in.isPressed(ui::kButtonA) || (in.touchPressed && contains(againButton(), in.touch));
        if (back) {
            if (machine_.state() == Machine::State::Failed) {
                problem_ = machine_.diagnostic();
                buffer_.moveTo(problem_.line - 1, 0);
                buffer_.end();
                keepCursorVisible();
            }
            screen_ = Screen::Edit;
            return {true, true};
        }
        if (again) {
            startProgram();
            return {true, true};
        }
    }
    r.top = machine_.takeDirty();
    r.bottom = machine_.state() != before;
    return r;
}

void App::chooseMenu(int item) {
    if (item < kExamples) {
        loadSource(exampleSource(item, lang_), true);
        screen_ = Screen::Edit;
    } else if (item == 6) {
        loadSource("", true);
        screen_ = Screen::Edit;
    } else if (item == 7) {
        if (!undo_.empty()) {
            const std::string current = buffer_.text();
            buffer_.setText(undo_);
            undo_ = current;
            scroll_ = 0;
            saveNow();
        }
        screen_ = Screen::Edit;
    } else if (item == 8) {
        lang_ = static_cast<Language>((static_cast<int>(lang_) + 1) %
                                      static_cast<int>(Language::Count));
        saveSettings();
    } else if (item == kMenuHelp) {
        openHelp();
    } else {
        screen_ = Screen::Edit;
    }
}

Redraw App::updateMenu(const ui::InputFrame& in) {
    int f = menuFocus_;
    // Two columns of 0..9, then "Hilfe" across the whole width.
    if ((in.isRepeated(ui::kButtonLeft) || in.isRepeated(ui::kButtonRight)) && f != kMenuHelp)
        f ^= 1;
    if (in.isRepeated(ui::kButtonUp)) f = f == kMenuHelp ? 8 : (f >= 2 ? f - 2 : kMenuHelp);
    if (in.isRepeated(ui::kButtonDown))
        f = f == kMenuHelp ? 0 : (f + 2 < kMenuHelp ? f + 2 : kMenuHelp);
    Redraw r;
    if (f != menuFocus_) {
        menuFocus_ = f;
        r.bottom = true;
    }
    int chosen = -1;
    if (in.isPressed(ui::kButtonA)) chosen = menuFocus_;
    if (in.isPressed(ui::kButtonB | ui::kButtonSelect)) chosen = 9;
    if (in.touchPressed) {
        for (int i = 0; i < kMenuItems; ++i) {
            if (contains(menuItem(i), in.touch)) {
                chosen = i;
                menuFocus_ = i;
            }
        }
    }
    if (chosen >= 0) {
        chooseMenu(chosen);
        return {true, true};
    }
    return r;
}

// ---------------------------------------------------------------- drawing

void App::drawCode(Canvas& top) {
    const gfx::Font& f = font();
    top.clear(e::night);
    top.fillRect({0, 0, kW, 14}, e::dusk);
    gfx::drawText(top, f, ">_", 5, 1, e::mint);
    gfx::drawText(top, f, "Stubn Code", 23, 1, e::text);
    top.hline(0, 13, 87, e::mint);
    const std::string where = std::string(tr(lang_, Text::HintLine)) + " " +
                              std::to_string(buffer_.row() + 1) + ":" +
                              std::to_string(buffer_.column() + 1);
    gfx::drawTextIn(top, f, where, {0, 0, kW - 4, 14}, e::muted, gfx::Align::Right);
    top.fillRect({0, 14, kGutter - 2, kCodeTop - 14 + kCodeRows * kRowHeight}, e::raised);

    const auto& lines = buffer_.lines();
    // Only decorate unused space. Never draw behind source or diagnostics.
    const int end = kCodeTop + (static_cast<int>(lines.size()) - scroll_) * kRowHeight;
    if (end < 120) {
        const Rect empty{kGutter - 2, end, kW - kGutter + 2, 174 - end};
        top.setClip(empty);
        ui::drawAlps(top, 50);
        top.tint(empty, e::night, 188);
        top.resetClip();
    }
    for (int i = 0; i < kCodeRows; ++i) {
        const int line = scroll_ + i;
        if (line >= static_cast<int>(lines.size())) break;
        const int y = kCodeTop + i * kRowHeight;
        if (line == buffer_.row()) {
            top.fillRect({0, y - 1, kW, kRowHeight}, e::active);
            top.vline(0, y - 1, kRowHeight, e::mint);
        }
        if (!problem_.ok() && problem_.line == line + 1) {
            top.fillRect({kGutter - 2, y - 1, kW - kGutter + 2, kRowHeight}, kLineBand);
        }
        gfx::drawTextIn(top, f, std::to_string(line + 1), {0, y, kGutter - 5, 11},
                        line == buffer_.row() ? e::mint : e::muted, gfx::Align::Right);
        drawCodeLine(top, lines[static_cast<std::size_t>(line)], kGutter, y);
        if (line == buffer_.row() && cursorOn_) {
            top.fillRect({kGutter + buffer_.column() * kCell - 1, y - 1, 2, 12}, e::lamp);
        }
    }

    // Bottom strip: the problem of the last run, or the button hints.
    const Rect strip{0, kH - 18, kW, 18};
    if (!problem_.ok()) {
        top.fillRect(strip, e::alert);
        const std::string msg = std::string(tr(lang_, Text::ErrorInLine)) + " " +
                                std::to_string(problem_.line) + ": " +
                                std::string(problemText(lang_, problem_.problem));
        gfx::drawTextIn(top, f, msg, strip.inset(4, 0), e::night, gfx::Align::Left);
    } else {
        top.fillRect(strip, e::raised);
        int x = 4;
        x = ui::drawButtonHint(top, x, kH - 15, "A", tr(lang_, Text::HintKey), e::muted, e::line,
                               e::text);
        x = ui::drawButtonHint(top, x + 6, kH - 15, "B", tr(lang_, Text::HintDelete), e::muted,
                               e::line, e::text);
        x = ui::drawButtonHint(top, x + 6, kH - 15, "Y", tr(lang_, Text::HintLine), e::muted,
                               e::line, e::text);
        ui::drawButtonHint(top, x + 6, kH - 15, "L", tr(lang_, Text::HintCursor), e::muted, e::line,
                           e::text);
    }
}

void App::drawEditBottom(Canvas& bottom) {
    ui::drawDusk(bottom);
    ui::drawPill(bottom, runButton(), tr(lang_, Text::Run), PillVariant::Primary, {});
    ui::drawPill(bottom, helpButton(), tr(lang_, Text::Help), PillVariant::Secondary, {});
    ui::drawPill(bottom, menuButton(), tr(lang_, Text::Menu), PillVariant::Secondary, {});
    for (int i = 0; i < 5; ++i) bottom.vline(16 + i, 12 + i, 9 - i * 2, e::night);
    keys_.draw(bottom);
}

void App::drawRunBottom(Canvas& bottom) {
    const gfx::Font& f = font();
    ui::drawDusk(bottom);
    ui::drawAlps(bottom);
    bottom.fillRoundRect({6, 82, 244, 63}, 9, e::night);
    gfx::drawTextIn(bottom, f, "Stubn Code", {0, 4, kW, 23}, e::text, gfx::Align::Center, 2);
    const Machine::State st = machine_.state();
    std::string status;
    gfx::Color color = e::text;
    switch (st) {
        case Machine::State::Running:
        case Machine::State::Waiting:
            status = tr(lang_, Text::Running);
            break;
        case Machine::State::Done:
            status = tr(lang_, stopped_ ? Text::Stopped : Text::Finished);
            break;
        case Machine::State::Failed:
            status = std::string(tr(lang_, Text::ErrorInLine)) + " " +
                     std::to_string(machine_.diagnostic().line) + ":\n" +
                     std::string(problemText(lang_, machine_.diagnostic().problem));
            color = e::alert;
            break;
        case Machine::State::Idle:
            break;
    }
    gfx::drawTextIn(bottom, f, gfx::wrapText(f, status, kW - 24), {12, 84, kW - 24, 60}, color,
                    gfx::Align::Center);
    const bool active = st == Machine::State::Running || st == Machine::State::Waiting;
    if (active) {
        ui::drawPill(bottom, stopButton(), tr(lang_, Text::Stop), PillVariant::Primary, {});
        ui::drawButtonHint(bottom, 8, 128, "START", tr(lang_, Text::Stop), e::muted, e::line,
                           e::text);
    } else {
        ui::drawPill(bottom, backButton(), tr(lang_, Text::Back), PillVariant::Secondary, {});
        ui::drawPill(bottom, againButton(), tr(lang_, Text::Again), PillVariant::Primary, {});
    }
}

void App::drawMenu(Canvas& top, Canvas& bottom) {
    const gfx::Font& f = font();
    // Top: a small reference card.
    top.clear(e::night);
    top.fillRect({0, 0, kW, 15}, e::dusk);
    gfx::drawText(top, f, tr(lang_, Text::Reference), 4, 2, e::muted);
    static constexpr std::string_view kRef[] = {
        "print x, \"Text\"   # ...",     "x = (1 + 2) * 3 % 4 / 5",
        "if x > 2 ... else ... end",     "while x <> 9 ... end",
        "for i = 1 to 9 step 2 ... end", "and or not  = <> < > <= >=",
        "cls c  color c  plot x,y,c",    "rect x,y,w,h,c  line x,y,x2,y2,c",
        "wait n  rnd(n)  abs(n)  key()",
    };
    int y = 17;
    for (std::string_view line : kRef) {
        drawCodeLine(top, line, 4, y);
        y += 13;
    }
    const std::string help = gfx::wrapText(f, tr(lang_, Text::KeyHelp), kW - 8);
    gfx::drawText(top, f, help, 4, y + 1, e::muted);
    // Colour swatches 0..15.
    for (int i = 0; i < scode::Screen::kColors; ++i) {
        const Rect sw{4 + i * 15, kH - 20, 14, 18};
        top.fillRect(sw, scode::Screen::color(i));
        top.strokeRect(sw, e::line);
        gfx::drawTextIn(top, f, std::to_string(i), sw,
                        (i == 0 || i == 3 || i == 4 || i == 8 || i == 13) ? c::white : c::ink);
    }

    ui::drawDusk(bottom);
    gfx::drawTextIn(bottom, f, tr(lang_, Text::Menu), {0, 0, kW, 26}, e::muted);
    for (int i = 0; i < kMenuItems; ++i) {
        std::string label;
        if (i < kExamples) {
            label = tr(lang_, exampleName(i));
        } else if (i == 6) {
            label = tr(lang_, Text::New);
        } else if (i == 7) {
            label = tr(lang_, Text::Undo);
        } else if (i == 8) {
            label = tr(lang_, Text::LanguageName);
        } else if (i == kMenuHelp) {
            label = tr(lang_, Text::Help);
        } else {
            label = tr(lang_, Text::Back);
        }
        const PillVariant v = i == 9 ? PillVariant::Primary : PillVariant::Secondary;
        ui::drawPill(bottom, menuItem(i), label, v, {i == menuFocus_, false});
    }
}

Redraw App::updateHelp(const ui::InputFrame& in) {
    constexpr int kItems = kHelpPages + 2;  // chapters, back, try it
    int f = helpFocus_;
    if (in.isRepeated(ui::kButtonLeft) || in.isRepeated(ui::kButtonRight)) f ^= 1;
    if (in.isRepeated(ui::kButtonUp)) f = f >= 2 ? f - 2 : f + kItems - 2;
    if (in.isRepeated(ui::kButtonDown)) f = f + 2 < kItems ? f + 2 : f % 2;
    // L / R leaf through the chapters.
    if (in.isRepeated(ui::kButtonL)) f = (helpPage_ + kHelpPages - 1) % kHelpPages;
    if (in.isRepeated(ui::kButtonR)) f = (helpPage_ + 1) % kHelpPages;
    int chosen = -1;
    if (in.touchPressed) {
        for (int i = 0; i < kHelpPages; ++i) {
            if (contains(helpChapter(i), in.touch)) f = i;
        }
        if (contains(helpBack(), in.touch)) chosen = kHelpPages;
        if (contains(helpTry(), in.touch)) chosen = kHelpPages + 1;
    }
    if (in.isPressed(ui::kButtonA)) chosen = f < kHelpPages ? kHelpPages + 1 : f;
    if (in.isPressed(ui::kButtonB)) chosen = kHelpPages;
    Redraw r;
    if (f != helpFocus_) {
        helpFocus_ = f;
        r.bottom = true;
        if (f < kHelpPages && f != helpPage_) {
            helpPage_ = f;
            r.top = true;
        }
    }
    if (chosen == kHelpPages) {
        screen_ = Screen::Edit;
        return {true, true};
    }
    if (chosen == kHelpPages + 1) {
        loadSource(std::string(helpCode(helpPage_)), true);
        screen_ = Screen::Edit;
        return {true, true};
    }
    return r;
}

void App::drawHelp(Canvas& top, Canvas& bottom) {
    const gfx::Font& f = font();
    top.clear(e::night);
    top.fillRect({0, 0, kW, 15}, e::dusk);
    gfx::drawText(top, f, helpTitle(lang_, helpPage_), 4, 2, e::lamp);
    gfx::drawTextIn(top, f, std::to_string(helpPage_ + 1) + " / " + std::to_string(kHelpPages),
                    {0, 0, kW - 4, 14}, e::muted, gfx::Align::Right);
    gfx::drawText(top, f, gfx::wrapText(f, helpBody(lang_, helpPage_), kW - 8), 4, 18, e::text);
    // The example in a code box at the bottom.
    const std::string_view code = helpCode(helpPage_);
    const int lines = gfx::countLines(code) - (code.ends_with('\n') ? 1 : 0);
    const Rect box{2, kH - 4 - lines * kRowHeight - 6, kW - 4, lines * kRowHeight + 6};
    top.fillRoundRect(box, 6, e::raised);
    top.vline(3, box.y + 5, box.h - 10, e::mint);
    int y = box.y + 4;
    std::size_t start = 0;
    while (start < code.size()) {
        std::size_t end = code.find('\n', start);
        if (end == std::string_view::npos) end = code.size();
        drawCodeLine(top, code.substr(start, end - start), 8, y);
        y += kRowHeight;
        start = end + 1;
    }

    ui::drawDusk(bottom);
    gfx::drawTextIn(bottom, f, tr(lang_, Text::Help), {0, 0, kW, 26}, e::muted);
    for (int i = 0; i < kHelpPages; ++i) {
        const ButtonState state{i == helpFocus_, i == helpPage_};
        ui::drawPill(bottom, helpChapter(i), helpTitle(lang_, i), PillVariant::Secondary, state);
    }
    ui::drawPill(bottom, helpBack(), tr(lang_, Text::Back), PillVariant::Secondary,
                 {helpFocus_ == kHelpPages, false});
    ui::drawPill(bottom, helpTry(), tr(lang_, Text::TryIt), PillVariant::Primary,
                 {helpFocus_ == kHelpPages + 1, false});
}

void App::draw(Canvas& top, Canvas& bottom, Redraw what) {
    switch (screen_) {
        case Screen::Edit:
            if (what.top) drawCode(top);
            if (what.bottom) drawEditBottom(bottom);
            break;
        case Screen::Run:
            if (what.top) machine_.screen().blit(top);
            if (what.bottom) drawRunBottom(bottom);
            break;
        case Screen::Menu:
            if (what.any()) drawMenu(top, bottom);
            break;
        case Screen::Help:
            if (what.any()) drawHelp(top, bottom);
            break;
    }
}

}  // namespace scode
