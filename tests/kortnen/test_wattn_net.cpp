#include <string>
#include <vector>

#include "test.hpp"
#include "wattn/net.hpp"

using namespace kortnen;
using namespace kortnen::wattn;
using namespace kortnen::wattn::net;

namespace {

SessionSeed seedOf(std::uint32_t n) {
    SessionSeed s{};
    for (std::size_t i = 0; i < s.size(); ++i)
        s[i] = static_cast<std::uint8_t>(n * 131u + i * 7u + (n >> 8));
    return s;
}

/// Runs the radio between one host and its guests for `frames` frames.
void exchange(HostSession& host, std::vector<ClientSession*> guests, int frames) {
    for (int f = 0; f < frames; ++f) {
        HostBuffer hb = host.buildPacket();
        for (std::size_t i = 0; i < guests.size(); ++i) {
            guests[i]->tick();
            guests[i]->receive(hb);
            host.receive(static_cast<int>(i) + 1, guests[i]->buildPacket());
        }
        host.tick();
    }
}

// Simulates the radio: every frame the host broadcasts, each client replies.
// Packets are dropped at random to prove the protocol tolerates loss.
struct Network {
    HostSession host;
    std::vector<ClientSession> clients;
    std::vector<CpuPlayer> brains;  // play for the human seats of clients and host
    Rng rng;
    int lossPercent;
    /// Optional man in the middle: may change the host's broadcast.
    void (*tamper)(HostBuffer&) = nullptr;

    Network(TableMode mode, int clientCount, std::uint64_t seed, int loss,
            const Rules& rules = Rules{})
        : host(mode, rules, 1000, seedOf(static_cast<std::uint32_t>(seed))),
          rng(seed),
          lossPercent(loss) {
        for (int i = 0; i < clientCount; ++i) {
            const auto token = 2000 + static_cast<std::uint32_t>(i);
            clients.emplace_back(token, "", seedOf(token * 3 + static_cast<std::uint32_t>(seed)));
        }
        for (int i = 0; i < kSeats; ++i) brains.emplace_back(seed + static_cast<std::uint64_t>(i));
    }

    bool lost() { return static_cast<int>(rng.below(100)) < lossPercent; }

    void frame() {
        HostBuffer hb = host.buildPacket();
        if (tamper) tamper(hb);
        for (std::size_t i = 0; i < clients.size(); ++i) {
            ClientSession& c = clients[i];
            c.tick();
            if (!lost()) c.receive(hb);
            ClientBuffer cb = c.buildPacket();
            if (!lost()) host.receive(static_cast<int>(i) + 1, cb);
        }
        host.tick();
    }

    // Lets the humans (host and clients) decide like CPU players would.
    void play() {
        Match* m = host.match();
        if (!m) return;
        const Game& g = m->game();
        if (g.phase() == Phase::HandOver) {
            m->nextHand();
            m->runCpus();
            return;
        }
        if (g.phase() == Phase::MatchOver) return;
        if (g.currentSeat() == 0) {
            if (m->submit(0, brains[0].decide(g.view(0)))) m->runCpus();
            return;
        }
        for (ClientSession& c : clients) {
            Match* r = c.match();
            if (!r || c.seat() < 0) continue;
            const Game& rg = r->game();
            if (rg.phase() == Phase::Play || rg.phase() == Phase::AnnounceSchlag ||
                rg.phase() == Phase::AnnounceTrump || rg.phase() == Phase::RaisePending ||
                rg.phase() == Phase::RequestPending) {
                if (rg.currentSeat() == c.seat() && r->log().size() == m->log().size())
                    c.submit(brains[static_cast<std::size_t>(c.seat())].decide(rg.view(c.seat())));
            }
        }
    }
};

/// Guests may only ever hold their own cards: every other unplayed card in
/// a replica is a placeholder.
bool replicasHoldOnlyOwnCards(const Network& net) {
    for (const ClientSession& c : net.clients) {
        const Match* r = c.match();
        if (!r) continue;
        for (int s = 0; s < kSeats; ++s) {
            if (s == c.seat()) continue;
            for (Card card : r->game().hand(s).cards())
                if (card != Card::weli()) return false;
        }
    }
    return true;
}

void playToEnd(Network& net, bool checkLeaks = false) {
    for (int i = 0; i < 200000 && net.host.match()->game().phase() != Phase::MatchOver; ++i) {
        net.play();
        net.frame();
        if (checkLeaks) {
            const bool guestsSeeOnlyOwnCards = replicasHoldOnlyOwnCards(net);
            CHECK(guestsSeeOnlyOwnCards);
            if (!guestsSeeOnlyOwnCards) return;
        }
    }
}

void runMatch(TableMode mode, int clientCount, std::uint64_t seed, int loss,
              const Rules& rules = Rules{}) {
    Network net(mode, clientCount, seed, loss, rules);
    for (int i = 0; i < 600 && !net.host.ready(); ++i) net.frame();
    CHECK(net.host.ready());
    CHECK(net.host.start());
    if (!net.host.match()) return;
    playToEnd(net, true);
    CHECK(net.host.match()->game().phase() == Phase::MatchOver);
    // Let the last entries reach everybody.
    for (int i = 0; i < 300; ++i) net.frame();
    for (ClientSession& c : net.clients) {
        CHECK(c.match() != nullptr);
        if (!c.match()) continue;
        const auto& guest = c.match()->log();
        const auto& host = net.host.match()->log();
        CHECK_EQ(guest.size(), host.size());
        for (std::size_t i = 0; i < guest.size() && i < host.size(); ++i) {
            const auto& call = host[i];
            if (call.action.kind == Action::Kind::AnnounceSchlag ||
                call.action.kind == Action::Kind::AnnounceTrump) {
                CHECK(!guest[i].action.hasCard);
                CHECK(call.action.hasCard);
            }
            // The Schlag that counts is the last one before the Trumpf: requests
            // may come in between.
            std::size_t k = i;
            if (call.action.kind == Action::Kind::AnnounceTrump)
                while (k > 0 && host[k].action.kind != Action::Kind::AnnounceSchlag) --k;
            const auto& schlag = host[k];
            if (call.action.kind == Action::Kind::AnnounceTrump && (c.seat() == call.seat || c.seat() == schlag.seat)) {
                const auto other = c.seat() == call.seat ? schlag.action.card : call.action.card;
                CHECK(guest[i].shownCard == other);
            } else {
                CHECK(!guest[i].shownCard);
            }
        }
        CHECK_EQ(c.match()->game().scores()[0], net.host.match()->game().scores()[0]);
        CHECK_EQ(c.match()->game().scores()[1], net.host.match()->game().scores()[1]);
        CHECK(c.verification() == Verification::Confirmed);
    }
    CHECK_EQ(static_cast<int>(net.host.replacedSeats()), 0);
}

/// Plays a whole match with a honest host and returns the guests' verdicts
/// after `tamper` has been applied to every broadcast.
Verification verdictWith(void (*tamper)(HostBuffer&)) {
    Network net(TableMode::TwoPartners, 1, 77, 0);
    for (int i = 0; i < 600 && !net.host.ready(); ++i) net.frame();
    CHECK(net.host.start());
    playToEnd(net);
    net.tamper = tamper;
    for (int i = 0; i < 300; ++i) net.frame();
    return net.clients[0].verification();
}

}  // namespace

TEST(actions_round_trip_through_encoding) {
    for (Card card : cards::wattenDeck()) {
        for (auto call : {Action::schlag(card), Action::trump(card)}) {
            const auto bytes = encodeAction(call);
            auto copy = decodeAction(bytes[0], bytes[1]);
            CHECK(copy && copy->hasCard && copy->card == card && copy->kind == call.kind);
        }
    }
    for (Action a : {Action::askBetter(), Action::askSwap()}) {
        const auto e = encodeAction(a);
        const auto d = decodeAction(e[0], e[1]);
        CHECK(d && d->kind == a.kind);
    }
    for (int i = 0; i < cards::kWattenDeckSize; ++i) {
        Action a = Action::play(Card::fromIndex(i));
        auto e = encodeAction(a);
        auto d = decodeAction(e[0], e[1]);
        CHECK(d && d->kind == Action::Kind::Play && d->card == a.card);
    }
    auto s = encodeAction(Action::schlag(Rank::Six));
    CHECK(decodeAction(s[0], s[1])->rank == Rank::Six);
    auto t = encodeAction(Action::trump(Suit::Oachl));
    CHECK(decodeAction(t[0], t[1])->suit == Suit::Oachl);
    CHECK(!decodeAction(2, 40).has_value());
    CHECK(!decodeAction(99, 0).has_value());
}

TEST(lobby_assigns_human_seats_in_join_order) {
    HostSession host(TableMode::TwoOpponents, Rules{}, 1, seedOf(1));
    CHECK_EQ(host.humansJoined(), 1);
    CHECK(!host.ready());
    ClientSession a(10, "", seedOf(10)), b(11, "", seedOf(11));
    host.receive(1, a.buildPacket());
    host.receive(2, b.buildPacket());  // table already full: ignored
    CHECK_EQ(host.humansJoined(), 2);
    CHECK(!host.ready());  // keys and random bytes still to come
    a.receive(host.buildPacket());
    b.receive(host.buildPacket());
    exchange(host, {&a}, 30);
    CHECK(host.ready());
    CHECK_EQ(a.seat(), 1);
    CHECK_EQ(b.seat(), -1);
    CHECK_EQ(a.humansJoined(), 2);
}

TEST(garbage_packets_are_ignored) {
    HostSession host(TableMode::FourHumans, Rules{}, 1, seedOf(1));
    std::array<std::uint8_t, 16> junk{};
    junk.fill(0xAB);
    host.receive(1, junk);
    CHECK_EQ(host.humansJoined(), 1);
    ClientSession c(5, "", seedOf(5));
    std::array<std::uint8_t, 4> tiny{};
    c.receive(tiny);
    CHECK(!c.heardFromHost());
}

TEST(lobby_timeout_frees_seat) {
    HostSession host(TableMode::TwoPartners, Rules{}, 1, seedOf(1));
    ClientSession a(10, "", seedOf(10));
    exchange(host, {&a}, 30);
    CHECK(host.ready());
    for (int i = 0; i <= kTimeoutFrames; ++i) host.tick();
    CHECK(!host.ready());
}

TEST(partners_match_over_perfect_link) {
    runMatch(TableMode::TwoPartners, 1, 1, 0);
}

TEST(opponents_match_over_lossy_link) {
    runMatch(TableMode::TwoOpponents, 1, 2, 30);
}

TEST(four_humans_over_very_lossy_link) {
    for (std::uint64_t seed = 3; seed < 6; ++seed) runMatch(TableMode::FourHumans, 3, seed, 50);
}

TEST(disconnected_player_is_replaced_by_cpu) {
    Network net(TableMode::FourHumans, 3, 9, 0);
    for (int i = 0; i < 600 && !net.host.ready(); ++i) net.frame();
    CHECK(net.host.start());
    for (int i = 0; i < 50; ++i) {
        net.play();
        net.frame();
    }
    // Client 2 (seat 2) vanishes.
    net.clients.erase(net.clients.begin() + 1);
    for (int i = 0; i < 100000 && net.host.match()->game().phase() != Phase::MatchOver; ++i) {
        net.play();
        net.frame();
    }
    CHECK(net.host.match()->game().phase() == Phase::MatchOver);
    CHECK_EQ(static_cast<int>(net.host.replacedSeats()), 1 << 2);
    // The remaining guests still confirm: the replaced seat may play anything legal.
    for (int i = 0; i < 300; ++i) net.frame();
    for (ClientSession& c : net.clients) CHECK(c.verification() == Verification::Confirmed);
}

TEST(client_notices_lost_host) {
    ClientSession c(3, "", seedOf(3));
    for (int i = 0; i <= kTimeoutFrames; ++i) c.tick();
    CHECK(c.hostLost());
}

TEST(names_are_exchanged_in_the_lobby_and_kept) {
    HostSession host(TableMode::TwoOpponents, Rules{}, 1, seedOf(1));
    host.setHostName("Vroni");
    ClientSession guest(7, "Hansi", seedOf(7));
    exchange(host, {&guest}, 30);
    CHECK_EQ(std::string(host.seatName(1)), std::string("Hansi"));
    CHECK_EQ(std::string(guest.seatName(0)), std::string("Vroni"));
    CHECK_EQ(std::string(guest.seatName(1)), std::string("Hansi"));
    CHECK(host.start());
    guest.receive(host.buildPacket());  // playing: no names in the packet
    CHECK_EQ(std::string(guest.seatName(0)), std::string("Vroni"));
}

TEST(names_are_cut_at_character_boundaries) {
    CHECK_EQ(std::string(makeName("Maximilianus").data()), std::string("Maximilianus"));
    CHECK_EQ(std::string(makeName("Maximilianus Long").data()), std::string("Maximilianus"));
    // 11 ASCII bytes + a 2-byte 'ü' would exceed 12 bytes: the 'ü' is dropped whole.
    CHECK_EQ(std::string(makeName("Abcdefghijkü").data()), std::string("Abcdefghijk"));
}

TEST(house_rules_reach_the_clients) {
    Rules r;
    r.blind = true;
    r.targetScore = 11;
    r.weliAlwaysTrump = true;
    r.limitRule = LimitRule::NoRaise;
    r.vierFoldPoints = 3;
    r.weliGuater = Rank::Ober;
    r.schlagSwap = false;
    HostSession host(TableMode::TwoPartners, r, 1, seedOf(1));
    ClientSession guest(7, "", seedOf(7));
    exchange(host, {&guest}, 30);
    CHECK(host.start());
    exchange(host, {&guest}, 3);  // the private deal reaches the guest
    CHECK(guest.match() != nullptr);
    if (!guest.match()) return;
    const Rules& got = guest.match()->setup().rules;
    CHECK(got.blind);
    CHECK_EQ(got.targetScore, 11);
    CHECK(got.weliAlwaysTrump);
    CHECK(got.limitRule == LimitRule::NoRaise);
    CHECK_EQ(got.vierFoldPoints, 3);
    CHECK(got.weliGuater == Rank::Ober);
    CHECK(!got.schlagSwap);
    CHECK(got.betterCards);
}

TEST(blindwatten_matches_are_confirmed) {
    Rules r;
    r.blind = true;
    runMatch(TableMode::TwoPartners, 1, 11, 0, r);
    runMatch(TableMode::FourHumans, 3, 12, 40, r);
}

namespace {

/// Plays a networked match in which the humans ask for everything they may
/// and always agree, so Schlags are taken back as often as possible.
void eagerMatch(std::uint64_t seed, int loss, const Rules& rules) {
    Network net(TableMode::FourHumans, 3, seed, loss, rules);
    for (int i = 0; i < 600 && !net.host.ready(); ++i) net.frame();
    CHECK(net.host.start());
    int better = 0, swaps = 0;
    const auto eager = [&](const Game& g, int seat) {
        const PlayerView v = g.view(seat);
        // Vorhand announces first, so that the dealer's requests take a Schlag back.
        if (g.phase() == Phase::AnnounceTrump && v.canAskBetter) return Action::askBetter();
        if (g.phase() == Phase::AnnounceTrump && v.canAskSwap) return Action::askSwap();
        if (g.phase() == Phase::RequestPending) return Action::accept();
        const Action a = net.brains[static_cast<std::size_t>(seat)].decide(v);
        const bool asks = a.kind == Action::Kind::AskBetter || a.kind == Action::Kind::AskSwap;
        return asks ? Action::schlag(v.hand[0]) : a;
    };
    Match& m = *net.host.match();
    for (int i = 0; i < 200000 && m.game().phase() != Phase::MatchOver; ++i) {
        const Game& g = m.game();
        if (g.phase() == Phase::HandOver) {
            m.nextHand();
        } else if (g.currentSeat() == 0) {
            CHECK(m.submit(0, eager(g, 0)));
        } else {
            for (ClientSession& c : net.clients) {
                const Match* r = c.match();
                if (r && r->game().currentSeat() == c.seat() && r->log().size() == m.log().size())
                    c.submit(eager(r->game(), c.seat()));
            }
        }
        net.frame();
        CHECK(replicasHoldOnlyOwnCards(net));
    }
    CHECK(m.game().phase() == Phase::MatchOver);
    for (const LogEntry& e : m.log()) {
        better += e.seat != LogEntry::kNextHand && e.action.kind == Action::Kind::AskBetter;
        swaps += e.seat != LogEntry::kNextHand && e.action.kind == Action::Kind::AskSwap;
    }
    CHECK_EQ(better, m.handsDealt());
    CHECK_EQ(swaps, m.handsDealt());
    for (int i = 0; i < 300; ++i) net.frame();
    for (ClientSession& c : net.clients) {
        CHECK(c.verification() == Verification::Confirmed);
        // Announcers got their new cards privately.
        int mine = 0;
        for (const LogEntry& e : c.match()->log()) mine += e.newCards.has_value();
        CHECK(mine > 0);
    }
}

}  // namespace

TEST(requests_work_over_the_radio) {
    eagerMatch(31, 0, Rules{});
    eagerMatch(32, 40, Rules{});
    // The Weli's Guater must survive the final reveal, too.
    Rules r;
    r.weliGuater = Rank::Ass;
    runMatch(TableMode::TwoPartners, 1, 35, 20, r);
}

TEST(taken_back_schlags_stay_hidden_but_verifiable_in_blindwatten) {
    Rules r;
    r.blind = true;
    eagerMatch(33, 0, r);
    eagerMatch(34, 40, r);
}

TEST(replay_checks_our_better_cards) {
    MatchSetup setup;
    setup.seed = 77;
    setup.rules.targetScore = 2;
    setup.seats = {SeatKind::Human, SeatKind::Human, SeatKind::Human, SeatKind::Human};
    Match m(setup);
    CHECK(m.submit(0, Action::askBetter()));
    CHECK(m.submit(3, Action::accept()));
    CHECK(m.betterDeal(0).has_value());
    CHECK(m.submit(0, Action::schlag(m.game().hand(0).cards()[0])));
    CHECK(m.submit(3, Action::trump(m.game().hand(3).cards()[0])));
    // The target is 2: "the four" may have to be decided first.
    if (m.game().phase() == Phase::RaisePending) CHECK(m.submit(m.game().currentSeat(), Action::accept()));
    CHECK(m.submit(1, Action::concede()));
    CHECK(m.game().phase() == Phase::MatchOver);
    std::vector<LogEntry> log = m.log();
    HandCards mine{};
    for (std::size_t i = 0; i < mine.size(); ++i) mine[i] = (*m.betterDeal(0))[0][i];
    const std::vector<Deal> deals{m.dealt(0)};
    const std::vector<HandPeeks> peeks{m.dealtPeeks(0)};
    log[1].newCards = mine;
    CHECK(verifyMatch(setup, log, 0, deals, peeks, 0, m.game().scores()) == Verification::Confirmed);
    std::swap((*log[1].newCards)[0], (*log[1].newCards)[1]);
    CHECK(verifyMatch(setup, log, 0, deals, peeks, 0, m.game().scores()) == Verification::Failed);
    log[1].newCards.reset();
    CHECK(verifyMatch(setup, log, 0, deals, peeks, 0, m.game().scores()) == Verification::Failed);
    // The other players have nothing to compare.
    CHECK(verifyMatch(setup, log, 1, deals, peeks, 0, m.game().scores()) == Verification::Confirmed);
}

TEST(lobby_settles_quickly_over_lossy_links) {
    // Commitments must not keep replacing each other (a livelock would never
    // let the host start).
    for (std::uint64_t seed = 20; seed < 40; ++seed) {
        Network net(TableMode::FourHumans, 3, seed, 50);
        int frames = 0;
        while (frames < 600 && !net.host.ready()) {
            net.frame();
            ++frames;
        }
        CHECK(frames < 600);
    }
}

TEST(seed_needs_everyones_random_bytes) {
    std::array<std::uint32_t, kSeats> tokens{1, 2, 3, 4};
    std::array<Secret, kSeats> secrets{};
    const std::uint64_t a = deriveSeed(tokens, secrets);
    secrets[2][5] = 1;  // one console changes one bit
    CHECK(deriveSeed(tokens, secrets) != a);
    CHECK(commitTo(secrets[2], 3) != commitTo(secrets[2], 4));
}

TEST(host_cannot_start_before_every_guest_committed) {
    HostSession host(TableMode::FourHumans, Rules{}, 1, seedOf(1));
    ClientSession a(10, "", seedOf(10)), b(11, "", seedOf(11)), c(12, "", seedOf(12));
    exchange(host, {&a, &b}, 60);
    CHECK(!host.start());  // seat 3 still empty
    exchange(host, {&a, &b, &c}, 60);
    CHECK(host.start());
}

TEST(honest_host_is_confirmed) {
    CHECK(verdictWith(nullptr) == Verification::Confirmed);
}

TEST(host_lying_about_random_bytes_is_caught) {
    // A host that wants another shuffle must reveal bytes that do not match
    // its commitment.
    CHECK(verdictWith([](HostBuffer& b) {
              if (b[2] == static_cast<std::uint8_t>(HostState::Playing) && b[20] == 1) b[32] ^= 1;
          }) == Verification::Failed);
}

TEST(replay_rejects_a_different_seed_or_a_cheating_cpu) {
    MatchSetup setup;
    setup.seed = 1234;
    setup.firstDealer = 3;
    setup.seats = {SeatKind::Human, SeatKind::Cpu, SeatKind::Human, SeatKind::Cpu};
    Match m(setup);
    CpuPlayer human(5);
    m.runCpus();
    for (int i = 0; i < 100000 && m.game().phase() != Phase::MatchOver; ++i) {
        const Game& g = m.game();
        if (g.phase() == Phase::HandOver) {
            m.nextHand();
        } else {
            m.submit(g.currentSeat(), human.decide(g.view(g.currentSeat())));
        }
        m.runCpus();
    }
    CHECK(m.game().phase() == Phase::MatchOver);
    std::vector<Deal> deals;
    std::vector<HandPeeks> peeks;
    for (int h = 0; h < m.handsDealt(); ++h) {
        deals.push_back(m.dealt(h));
        peeks.push_back(m.dealtPeeks(h));
    }
    const auto& log = m.log();
    const auto scores = m.game().scores();
    CHECK(verifyMatch(setup, log, 0, deals, peeks, 0, scores) == Verification::Confirmed);

    MatchSetup other = setup;
    other.seed = 1235;
    CHECK(verifyMatch(other, log, 0, deals, peeks, 0, scores) == Verification::Failed);

    std::array<int, 2> fake = scores;
    fake[0] += 1;
    CHECK(verifyMatch(setup, log, 0, deals, peeks, 0, fake) == Verification::Failed);

    // A CPU that does something else than the fair CPU would have done.
    std::vector<LogEntry> bent(log.begin(), log.end());
    bool changed = false;
    for (std::size_t i = 0; i < bent.size() && !changed; ++i) {
        LogEntry& e = bent[i];
        if (e.seat == 1 && e.action.kind == Action::Kind::AnnounceSchlag) {
            e.action = Action::schlag(e.action.rank == Rank::Six ? Rank::Seven : Rank::Six);
            changed = true;
        }
    }
    CHECK(changed);
    CHECK(verifyMatch(setup, bent, 0, deals, peeks, 0, scores) == Verification::Failed);
}

TEST_MAIN()
