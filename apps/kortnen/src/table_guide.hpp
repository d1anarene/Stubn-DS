#pragma once

#include <functional>
#include <optional>

#include "help_strings.hpp"
#include "stubn/gfx/geometry.hpp"
#include "stubn/ui/coach.hpp"
#include "wattn/advisor.hpp"
#include "wattn/match.hpp"
#include "wattn_help.hpp"

namespace kortnen {

/// Hooks that let a guide (the beginner assistant or the tutorial) explain
/// what happens at the Wattn table. All hooks get the game *as shown* to the
/// local player and may only queue coach messages; they never change the game.
class TableGuide {
public:
    struct Env {
        const wattn::Game& game;
        int me;
        Language lang;
        stubn::ui::Coach& coach;
        const SeatNamer& name;
        std::function<stubn::gfx::Rect(int seat)> plaque;  ///< Seat plaque on the top screen.
    };

    virtual ~TableGuide() = default;

    virtual void onHandShown(const Env&) {}
    virtual void onEntryShown(const Env&, const wattn::LogEntry&) {}
    virtual void onHumanTurn(const Env&) {}
    virtual void onTrickShown(const Env&, const wattn::TrickExplanation&) {}
    virtual void onResultShown(const Env&) {}

    /// The only action the local player may take now (tutorials), if any.
    virtual std::optional<wattn::Action> required(const wattn::Game&, int /*me*/) const { return std::nullopt; }
    /// Show the recommendation star and tip line.
    virtual bool showsAdvice() const { return true; }
    /// Short instruction for the status bar (overrides the normal text).
    virtual std::string instruction(const wattn::Game&, int /*me*/, Language) const { return {}; }
};

/// Beginner assistance for normal games: explains each concept the first
/// time it matters.
class Assistant final : public TableGuide {
public:
    void onHandShown(const Env& env) override;
    void onEntryShown(const Env& env, const wattn::LogEntry& e) override;
    void onHumanTurn(const Env& env) override;
    void onTrickShown(const Env& env, const wattn::TrickExplanation& e) override;
    void onResultShown(const Env& env) override;
};

}  // namespace kortnen
