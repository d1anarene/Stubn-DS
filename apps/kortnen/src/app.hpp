#pragma once

#include <array>
#include <optional>

#include "stubn/gfx/canvas.hpp"
#include "stubn/ui/focus_list.hpp"
#include "stubn/ui/input.hpp"
#include "screen.hpp"
#include "strings.hpp"
#include "multiplayer_screen.hpp"
#include "radio.hpp"
#include "settings.hpp"
#include "tutorial.hpp"
#include "wattn_screen.hpp"

namespace kortnen {

/// Title screen: logo on top, main menu on the touchscreen.
class TitleScreen {
public:
    enum Item { kPlay, kLearn, kMultiplayer, kLanguage, kSettings, kItemCount };

    TitleScreen();

    struct Outcome {
        Redraw redraw;
        std::optional<ScreenId> navigate;
        Launch launch = Launch::None;
    };
    Outcome update(const stubn::ui::InputFrame& input, Context& ctx);
    void drawTop(stubn::gfx::Canvas& canvas, const Context& ctx) const;
    void drawBottom(stubn::gfx::Canvas& canvas, const Context& ctx) const;

    const stubn::ui::FocusList& menu() const { return menu_; }
    static std::array<stubn::gfx::Rect, kItemCount> itemRects();

private:
    stubn::ui::FocusList menu_;
};

/// Settings: house rules for Wattn. The top screen explains the focused
/// option (or shows the about text when "Back" is focused).
class SettingsScreen {
public:
    enum Item { kTarget, kTrumpRule, kGuater, kLimit, kWeli, kBack, kItemCount };

    SettingsScreen();

    struct Outcome {
        Redraw redraw;
        bool back = false;
        bool changed = false;  ///< Settings changed (save them).
    };
    Outcome update(const stubn::ui::InputFrame& input, Context& ctx);
    void drawTop(stubn::gfx::Canvas& canvas, const Context& ctx) const;
    void drawBottom(stubn::gfx::Canvas& canvas, const Context& ctx) const;

    void enter() { list_.setFocused(0); }
    static std::array<stubn::gfx::Rect, kItemCount> itemRects();

private:
    stubn::ui::FocusList list_;
};

/// The whole application, independent of the platform: feed it one
/// InputFrame per frame and draw when it reports changes.
class App {
public:
    /// `radio` and `settings` must outlive the App. Null radio means no
    /// wireless (desktop); null settings means nothing is remembered.
    explicit App(Radio* radio = nullptr, const SettingsFile* settings = nullptr);

    /// Advances one frame. Returns which screens must be redrawn.
    Redraw update(const stubn::ui::InputFrame& input);
    void draw(stubn::gfx::Canvas& top, stubn::gfx::Canvas& bottom, Redraw which) const;

    ScreenId screen() const { return screen_; }
    const Context& context() const { return ctx_; }
    void saveSettings() const;
    const WattnScreen& wattn() const { return wattn_; }
    const MultiplayerScreen& multiplayer() const { return multiplayer_; }

private:
    Context ctx_;
    ScreenId screen_ = ScreenId::Title;
    TitleScreen title_;
    const SettingsFile* settingsFile_;
    NullRadio noRadio_;
    Radio& radio_;
    WattnScreen wattn_;
    Tutorial tutorial_;
    MultiplayerScreen multiplayer_;
    bool networkGame_ = false;
    SettingsScreen settings_;
    std::uint64_t frames_ = 0;
};

}  // namespace kortnen
