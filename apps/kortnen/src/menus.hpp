#pragma once

#include <array>
#include <optional>
#include <vector>

#include "screen.hpp"
#include "stubn/gfx/canvas.hpp"
#include "stubn/ui/focus_list.hpp"
#include "stubn/ui/input.hpp"
#include "stubn/ui/keyboard.hpp"
#include "stubn/ui/option_list.hpp"

namespace kortnen {

/// Kortnen DS title: the game collection.
class TitleScreen {
public:
    enum Item { kWattn, kLanguage, kAppearance, kItemCount };
    TitleScreen();
    MenuOutcome update(const stubn::ui::InputFrame& input, Context& ctx);
    void drawTop(stubn::gfx::Canvas& canvas, const Context& ctx) const;
    void drawBottom(stubn::gfx::Canvas& canvas, const Context& ctx) const;
    static std::array<stubn::gfx::Rect, kItemCount> itemRects();

private:
    stubn::ui::FocusList menu_;
};

/// The Wattn main menu.
class WattnMenuScreen {
public:
    enum Item { kNew, kContinue, kMultiplayer, kLearn, kSettings, kBack, kItemCount };
    WattnMenuScreen();
    void enter(std::optional<Text> notice = std::nullopt);
    MenuOutcome update(const stubn::ui::InputFrame& input, Context& ctx);
    void drawTop(stubn::gfx::Canvas& canvas, const Context& ctx) const;
    void drawBottom(stubn::gfx::Canvas& canvas, const Context& ctx) const;
    static std::array<stubn::gfx::Rect, kItemCount> itemRects();

private:
    stubn::ui::FocusList menu_;
    std::optional<Text> notice_;
};

/// Match configuration: before a new game, as default settings, or (short
/// version) from the pause menu during a game.
class GameSetupScreen {
public:
    enum class Mode { NewGame, Defaults, InGame };
    enum class Row {
        Name, Difficulty, Target, GameMode, Speed, Confirm, Assist,
        Obligation, SchlagSwap, BetterCards, Guater, WeliGuater, Limit, Weli, Appearance, Start, Back,
    };
    GameSetupScreen();
    void enter(Mode mode);
    Mode mode() const { return mode_; }
    MenuOutcome update(const stubn::ui::InputFrame& input, Context& ctx);
    void drawTop(stubn::gfx::Canvas& canvas, const Context& ctx) const;
    void drawBottom(stubn::gfx::Canvas& canvas, const Context& ctx) const;

    /// Rows shown in the current mode, top to bottom.
    std::vector<Row> rows() const;
    const stubn::ui::OptionList& list() const { return list_; }

private:
    std::vector<stubn::ui::OptionRow> optionRows(const Context& ctx) const;

    Mode mode_ = Mode::NewGame;
    stubn::ui::OptionList list_;
};

/// Enter the player name with the on-screen keyboard.
class NameScreen {
public:
    NameScreen();
    void enter(const Context& ctx);
    MenuOutcome update(const stubn::ui::InputFrame& input, Context& ctx);
    void drawTop(stubn::gfx::Canvas& canvas, const Context& ctx) const;
    void drawBottom(stubn::gfx::Canvas& canvas, const Context& ctx) const;
    const stubn::ui::Keyboard& keyboard() const { return keyboard_; }

private:
    stubn::ui::Keyboard keyboard_;
};

/// Personal look and sound: language, card deck, back, table, sound,
/// animations — with a live preview on the top screen.
class AppearanceScreen {
public:
    enum class Row { Language, Deck, Back, Table, Music, Sound, Animations, CardFigures, Done };
    AppearanceScreen();
    void enter() { list_.setFocused(0, kRows); }
    MenuOutcome update(const stubn::ui::InputFrame& input, Context& ctx);
    void drawTop(stubn::gfx::Canvas& canvas, const Context& ctx) const;
    void drawBottom(stubn::gfx::Canvas& canvas, const Context& ctx) const;
    const stubn::ui::OptionList& list() const { return list_; }
    static constexpr int kRows = 7;

private:
    std::vector<stubn::ui::OptionRow> optionRows(const Context& ctx) const;
    stubn::ui::OptionList list_;
};

/// Draws the shared footer with control hints.
void drawMenuHints(stubn::gfx::Canvas& canvas, const Context& ctx, bool withMove, bool withBack);

}  // namespace kortnen
