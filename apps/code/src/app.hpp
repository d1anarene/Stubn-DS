#pragma once

// Stubn Code: write and run tiny Zirbl programs on the DS. Top screen shows
// the code (or the running program's picture), the bottom screen the
// keyboard and buttons. Platform independent; the DS entry point and the
// desktop preview drive it.

#include <cstdint>
#include <string>

#include "editor.hpp"
#include "keys.hpp"
#include "script.hpp"
#include "strings.hpp"
#include "stubn/gfx/canvas.hpp"
#include "stubn/ui/input.hpp"

namespace scode {

struct Redraw {
    bool top = false;
    bool bottom = false;
    bool any() const { return top || bottom; }
};

class App {
public:
    enum class Screen { Edit, Run, Menu, Help };

    /// `dataDir`: folder for the program and settings (empty: nothing is
    /// saved, e.g. in tests and previews).
    explicit App(std::string dataDir = {});

    Redraw update(const stubn::ui::InputFrame& in);
    void draw(gfx::Canvas& top, gfx::Canvas& bottom, Redraw what);

    Screen screen() const { return screen_; }
    Language language() const { return lang_; }
    const TextBuffer& buffer() const { return buffer_; }
    TextBuffer& buffer() { return buffer_; }
    const Machine& machine() const { return machine_; }
    /// Problem of the last run, shown in the editor until the next edit.
    const Diagnostic& lastProblem() const { return problem_; }

    // Layout (bottom screen), for touch and tests.
    static gfx::Rect runButton() { return {4, 2, 96, 28}; }
    static gfx::Rect helpButton() { return {104, 2, 72, 28}; }
    static gfx::Rect menuButton() { return {180, 2, 72, 28}; }
    static gfx::Rect keyboardArea() { return {2, 34, 252, 155}; }
    static gfx::Rect stopButton() { return {4, 152, 248, 34}; }
    static gfx::Rect backButton() { return {4, 152, 120, 34}; }
    static gfx::Rect againButton() { return {132, 152, 120, 34}; }
    /// Menu: 0..5 examples, 6 new, 7 undo, 8 language, 9 back, 10 help.
    static gfx::Rect menuItem(int i);
    static constexpr int kMenuItems = 11;
    static constexpr int kMenuHelp = 10;
    /// Help: chapter buttons, back and "try it".
    static gfx::Rect helpChapter(int i) {
        return {i % 2 == 0 ? 4 : 130, 30 + (i / 2) * 30, 122, 28};
    }
    static gfx::Rect helpBack() { return {4, 152, 120, 34}; }
    static gfx::Rect helpTry() { return {132, 152, 120, 34}; }
    int helpPage() const { return helpPage_; }

    /// Steps the program may run per frame.
    static constexpr int kStepsPerFrame = 3000;
    static constexpr int kCodeRows = 13;

    void startProgram();
    void saveNow();

private:
    Redraw updateEdit(const stubn::ui::InputFrame& in);
    Redraw updateRun(const stubn::ui::InputFrame& in);
    Redraw updateMenu(const stubn::ui::InputFrame& in);
    Redraw updateHelp(const stubn::ui::InputFrame& in);
    void openHelp();
    void drawHelp(gfx::Canvas& top, gfx::Canvas& bottom);
    Redraw applyKey(const CodeKeys::Result& key);
    void chooseMenu(int item);
    void loadSource(const std::string& source, bool keepUndo);
    void edited();
    void keepCursorVisible();
    void drawCode(gfx::Canvas& top);
    void drawEditBottom(gfx::Canvas& bottom);
    void drawRunBottom(gfx::Canvas& bottom);
    void drawMenu(gfx::Canvas& top, gfx::Canvas& bottom);
    std::string programPath() const;
    std::string settingsPath() const;
    void saveSettings() const;

    Screen screen_ = Screen::Edit;
    Language lang_ = Language::German;
    TextBuffer buffer_;
    CodeKeys keys_{keyboardArea()};
    Machine machine_;
    Diagnostic problem_;
    std::string undo_;  ///< Program before the last example/new.
    std::string dataDir_;
    int scroll_ = 0;  ///< First code line shown.
    int menuFocus_ = 0;
    int helpPage_ = 0;
    int helpFocus_ = 0;  ///< 0..7 chapters, 8 back, 9 try it.
    std::uint32_t tick_ = 0;
    int unsaved_ = 0;  ///< Frames since an unsaved edit (0: saved).
    bool cursorOn_ = true;
    bool stopped_ = false;  ///< The player stopped the program.
};

}  // namespace scode
