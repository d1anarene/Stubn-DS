#include <string>
#include <vector>

#include "test.hpp"
#include "wattn/net.hpp"

using namespace kortnen;
using namespace kortnen::wattn;
using namespace kortnen::wattn::net;

namespace {

// Simulates the radio: every frame the host broadcasts, each client replies.
// Packets are dropped at random to prove the protocol tolerates loss.
struct Network {
    HostSession host;
    std::vector<ClientSession> clients;
    std::vector<CpuPlayer> brains;  // play for the human seats of clients and host
    Rng rng;
    int lossPercent;

    Network(TableMode mode, int clientCount, std::uint64_t seed, int loss)
        : host(mode, Rules{}, 1000), rng(seed), lossPercent(loss) {
        for (int i = 0; i < clientCount; ++i) clients.emplace_back(2000 + static_cast<std::uint32_t>(i));
        for (int i = 0; i < kSeats; ++i) brains.emplace_back(seed + static_cast<std::uint64_t>(i));
    }

    bool lost() { return static_cast<int>(rng.below(100)) < lossPercent; }

    void frame() {
        HostBuffer hb = host.buildPacket();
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
                rg.phase() == Phase::AnnounceTrump || rg.phase() == Phase::RaisePending) {
                if (rg.currentSeat() == c.seat() && r->log().size() == m->log().size())
                    c.submit(brains[static_cast<std::size_t>(c.seat())].decide(rg.view(c.seat())));
            }
        }
    }
};

void runMatch(TableMode mode, int clientCount, std::uint64_t seed, int loss) {
    Network net(mode, clientCount, seed, loss);
    for (int i = 0; i < 300 && !net.host.ready(); ++i) net.frame();
    CHECK(net.host.ready());
    CHECK(net.host.start(seed * 7919));
    for (int i = 0; i < 200000 && net.host.match()->game().phase() != Phase::MatchOver; ++i) {
        net.play();
        net.frame();
    }
    CHECK(net.host.match()->game().phase() == Phase::MatchOver);
    // Let the last entries reach everybody.
    for (int i = 0; i < 300; ++i) net.frame();
    for (ClientSession& c : net.clients) {
        CHECK(c.match() != nullptr);
        if (!c.match()) continue;
        CHECK_EQ(c.match()->log().size(), net.host.match()->log().size());
        CHECK_EQ(c.match()->game().scores()[0], net.host.match()->game().scores()[0]);
        CHECK_EQ(c.match()->game().scores()[1], net.host.match()->game().scores()[1]);
    }
    CHECK_EQ(static_cast<int>(net.host.replacedSeats()), 0);
}

}  // namespace

TEST(actions_round_trip_through_encoding) {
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
    HostSession host(TableMode::TwoOpponents, Rules{}, 1);
    CHECK_EQ(host.humansJoined(), 1);
    CHECK(!host.ready());
    ClientSession a(10), b(11);
    host.receive(1, a.buildPacket());
    host.receive(2, b.buildPacket());  // table already full: ignored
    CHECK(host.ready());
    a.receive(host.buildPacket());
    b.receive(host.buildPacket());
    CHECK_EQ(a.seat(), 1);
    CHECK_EQ(b.seat(), -1);
    CHECK_EQ(a.humansJoined(), 2);
}

TEST(garbage_packets_are_ignored) {
    HostSession host(TableMode::FourHumans, Rules{}, 1);
    std::array<std::uint8_t, 16> junk{};
    junk.fill(0xAB);
    host.receive(1, junk);
    CHECK_EQ(host.humansJoined(), 1);
    ClientSession c(5);
    std::array<std::uint8_t, 4> tiny{};
    c.receive(tiny);
    CHECK(!c.heardFromHost());
}

TEST(lobby_timeout_frees_seat) {
    HostSession host(TableMode::TwoPartners, Rules{}, 1);
    ClientSession a(10);
    host.receive(1, a.buildPacket());
    CHECK(host.ready());
    for (int i = 0; i <= kTimeoutFrames; ++i) host.tick();
    CHECK(!host.ready());
}

TEST(partners_match_over_perfect_link) { runMatch(TableMode::TwoPartners, 1, 1, 0); }

TEST(opponents_match_over_lossy_link) { runMatch(TableMode::TwoOpponents, 1, 2, 30); }

TEST(four_humans_over_very_lossy_link) {
    for (std::uint64_t seed = 3; seed < 6; ++seed) runMatch(TableMode::FourHumans, 3, seed, 50);
}

TEST(disconnected_player_is_replaced_by_cpu) {
    Network net(TableMode::FourHumans, 3, 9, 0);
    for (int i = 0; i < 10; ++i) net.frame();
    CHECK(net.host.start(42));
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
}

TEST(client_notices_lost_host) {
    ClientSession c(3);
    for (int i = 0; i <= kTimeoutFrames; ++i) c.tick();
    CHECK(c.hostLost());
}

TEST(names_are_exchanged_in_the_lobby_and_kept) {
    HostSession host(TableMode::TwoOpponents, Rules{}, 1);
    host.setHostName("Vroni");
    ClientSession guest(7, "Hansi");
    host.receive(1, guest.buildPacket());
    guest.receive(host.buildPacket());
    CHECK_EQ(std::string(host.seatName(1)), std::string("Hansi"));
    CHECK_EQ(std::string(guest.seatName(0)), std::string("Vroni"));
    CHECK_EQ(std::string(guest.seatName(1)), std::string("Hansi"));
    CHECK(host.start(5));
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
    HostSession host(TableMode::TwoPartners, r, 1);
    ClientSession guest(7);
    host.receive(1, guest.buildPacket());
    CHECK(host.start(9));
    guest.receive(host.buildPacket());
    CHECK(guest.match() != nullptr);
    const Rules& got = guest.match()->setup().rules;
    CHECK(got.blind);
    CHECK_EQ(got.targetScore, 11);
    CHECK(got.weliAlwaysTrump);
    CHECK(got.limitRule == LimitRule::NoRaise);
    CHECK_EQ(got.vierFoldPoints, 3);
}

TEST_MAIN()
