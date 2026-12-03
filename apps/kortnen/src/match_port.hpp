#pragma once

#include <optional>
#include <string_view>

#include "savegame.hpp"
#include "wattn/match.hpp"

namespace kortnen {

/// Connects the Wattn table UI to a match, wherever it runs: locally against
/// CPUs, on this console as network host, or on a host console we joined.
/// Fair-play check of a finished networked match (docs/design/fair-play.md).
enum class ResultCheck : std::uint8_t {
    None,       ///< Local game: nothing to check.
    Checking,   ///< Waiting for the revealed random bytes (or the guests' verdicts).
    Confirmed,  ///< Replayed and found identical.
    Failed,     ///< Some console could not reproduce the result.
};

class MatchPort {
public:
    virtual ~MatchPort() = default;

    /// The authoritative (or replicated) match. The UI replays its log.
    virtual const wattn::Match& match() const = 0;
    /// Seat of the player holding this console.
    virtual int localSeat() const = 0;
    /// Sends the local player's action to the authority.
    virtual void submit(const wattn::Action& action) = 0;
    /// Whether this console decides when the next hand is dealt.
    virtual bool canAdvanceHand() const = 0;
    virtual void advanceHand() = 0;
    /// Per-frame work: CPU moves, networking.
    virtual void update() = 0;
    /// False once a network connection is lost.
    virtual bool connected() const { return true; }
    /// Whether this match can be saved and continued later.
    virtual bool savable() const { return false; }
    /// Whether a person (rather than a CPU) plays `seat`. Used for names.
    virtual bool humanAt(int seat) const { return seat == localSeat(); }
    /// Name of the person at `seat`, if known.
    virtual std::string_view humanName(int /*seat*/) const { return {}; }
    virtual ResultCheck resultCheck() const { return ResultCheck::None; }
};

/// Singleplayer: the human in seat 0, CPUs elsewhere, all on this console.
class LocalPort final : public MatchPort {
public:
    void start(const wattn::MatchSetup& setup) {
        match_.emplace(setup);
        match_->runCpus();
    }
    /// Continues a saved match.
    void restore(const SavedMatch& saved) {
        match_.emplace(restoreMatch(saved));
        match_->runCpus();
    }

    const wattn::Match& match() const override { return *match_; }
    int localSeat() const override { return 0; }
    void submit(const wattn::Action& action) override {
        if (match_->submit(localSeat(), action)) match_->runCpus();
    }
    bool canAdvanceHand() const override { return true; }
    void advanceHand() override {
        if (match_->nextHand()) match_->runCpus();
    }
    void update() override {}
    bool savable() const override { return true; }

private:
    std::optional<wattn::Match> match_;
};

}  // namespace kortnen
