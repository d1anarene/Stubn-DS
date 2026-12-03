#pragma once

#include "match_port.hpp"
#include "radio.hpp"
#include "wattn/net.hpp"

namespace kortnen {

inline ResultCheck toCheck(wattn::net::Verification v) {
    switch (v) {
        case wattn::net::Verification::Confirmed: return ResultCheck::Confirmed;
        case wattn::net::Verification::Failed: return ResultCheck::Failed;
        case wattn::net::Verification::Pending:
        default: return ResultCheck::Checking;
    }
}

/// This console hosts a networked match (seat 0) and is its authority.
class HostPort final : public MatchPort {
public:
    HostPort(wattn::net::HostSession& session, Radio& radio) : session_(session), radio_(radio) {}

    const wattn::Match& match() const override { return *session_.match(); }
    int localSeat() const override { return 0; }
    void submit(const wattn::Action& a) override {
        if (session_.match()->submit(0, a)) session_.match()->runCpus();
    }
    bool canAdvanceHand() const override { return true; }
    void advanceHand() override {
        if (session_.match()->nextHand()) session_.match()->runCpus();
    }
    void update() override { pump(session_, radio_); }
    bool humanAt(int seat) const override { return session_.seatTokens()[static_cast<std::size_t>(seat)] != 0; }
    std::string_view humanName(int seat) const override { return session_.seatName(seat); }
    /// The host trusts its own match; what counts is whether every guest confirmed it.
    ResultCheck resultCheck() const override { return toCheck(session_.guestsVerdict()); }

    /// One frame of host networking (also used by the lobby).
    static void pump(wattn::net::HostSession& session, Radio& radio) {
        radio.hostReceive(
            [](void* ctx, int link, std::span<const std::uint8_t> p) {
                static_cast<wattn::net::HostSession*>(ctx)->receive(link, p);
            },
            &session);
        session.tick();
        auto packet = session.buildPacket();
        radio.hostSend(packet);
    }

private:
    wattn::net::HostSession& session_;
    Radio& radio_;
};

/// This console joined a host and shows its replica of the match.
class ClientPort final : public MatchPort {
public:
    ClientPort(wattn::net::ClientSession& session, Radio& radio) : session_(session), radio_(radio) {}

    const wattn::Match& match() const override { return *session_.match(); }
    int localSeat() const override { return session_.seat(); }
    void submit(const wattn::Action& a) override { session_.submit(a); }
    bool canAdvanceHand() const override { return false; }
    void advanceHand() override {}
    void update() override { pump(session_, radio_); }
    bool connected() const override { return !session_.hostLost(); }
    bool humanAt(int seat) const override { return session_.seatTokens()[static_cast<std::size_t>(seat)] != 0; }
    std::string_view humanName(int seat) const override { return session_.seatName(seat); }
    ResultCheck resultCheck() const override { return toCheck(session_.verification()); }

    static void pump(wattn::net::ClientSession& session, Radio& radio) {
        wattn::net::HostBuffer in{};
        session.tick();
        while (radio.clientReceive(in)) session.receive(in);
        auto packet = session.buildPacket();
        radio.clientSend(packet);
    }

private:
    wattn::net::ClientSession& session_;
    Radio& radio_;
};

}  // namespace kortnen
