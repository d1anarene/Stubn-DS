#pragma once

// "Watten lernen": a scripted two-hand match against the CPUs that explains
// every concept the moment it becomes relevant. The deals and every action
// are fixed, so the lesson always unfolds the same way; the player performs
// their own moves (the required card or button pulses).

#include <optional>
#include <vector>

#include "match_port.hpp"
#include "table_guide.hpp"

namespace kortnen {

class Tutorial final : public MatchPort, public TableGuide {
public:
    static constexpr int kTargetScore = 5;

    Tutorial();
    void start();

    // MatchPort
    const wattn::Match& match() const override { return *match_; }
    int localSeat() const override { return 0; }
    void submit(const wattn::Action& action) override;
    bool canAdvanceHand() const override { return true; }
    void advanceHand() override;
    void update() override;

    // TableGuide
    void onHandShown(const Env& env) override;
    void onEntryShown(const Env& env, const wattn::LogEntry& e) override;
    void onHumanTurn(const Env& env) override;
    void onTrickShown(const Env& env, const wattn::TrickExplanation& e) override;
    void onResultShown(const Env& env) override;
    std::optional<wattn::Action> required(const wattn::Game& game, int me) const override;
    bool showsAdvice() const override { return false; }
    std::string instruction(const wattn::Game& game, int me, Language lang) const override;

    /// The lesson's deals and moves (also used by tests).
    static wattn::MatchSetup setup();
    static const std::vector<wattn::LogEntry>& script();

private:
    std::optional<wattn::Match> match_;
};

}  // namespace kortnen
