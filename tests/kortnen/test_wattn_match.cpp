#include "test.hpp"
#include "wattn/match.hpp"

using namespace kortnen::wattn;

namespace {

MatchSetup allCpu(std::uint64_t seed) {
    MatchSetup s;
    s.seed = seed;
    s.seats = {SeatKind::Cpu, SeatKind::Cpu, SeatKind::Cpu, SeatKind::Cpu};
    return s;
}

}  // namespace

TEST(cpu_only_match_runs_to_the_end) {
    Match m(allCpu(5));
    for (int hands = 0; hands < 100 && m.game().phase() != Phase::MatchOver; ++hands) {
        m.runCpus();
        if (m.game().phase() == Phase::HandOver) CHECK(m.nextHand());
    }
    CHECK(m.game().phase() == Phase::MatchOver);
}

TEST(replica_replaying_log_matches_authority) {
    for (std::uint64_t seed = 1; seed <= 50; ++seed) {
        Match host(allCpu(seed));
        while (host.game().phase() != Phase::MatchOver) {
            host.runCpus();
            if (host.game().phase() == Phase::HandOver) host.nextHand();
        }
        Match replica(host.setup());
        for (const LogEntry& e : host.log()) CHECK(replica.appendFromHost(e));
        CHECK(replica.game().phase() == Phase::MatchOver);
        CHECK_EQ(replica.game().scores()[0], host.game().scores()[0]);
        CHECK_EQ(replica.game().scores()[1], host.game().scores()[1]);
        CHECK_EQ(replica.log().size(), host.log().size());
    }
}

TEST(submit_rejects_illegal_and_wrong_seat) {
    MatchSetup s;
    s.seats = {SeatKind::Human, SeatKind::Human, SeatKind::Human, SeatKind::Human};
    Match m(s);
    const int vorhand = m.game().vorhand();
    CHECK(!m.submit((vorhand + 1) % 4, Action::schlag(Rank::Ass)));
    CHECK(m.log().empty());
    CHECK(!m.submit(vorhand, Action::schlag(Rank::Ass)));
    CHECK(m.submit(vorhand, Action::schlag(m.game().hand(vorhand).cards()[0])));
    CHECK_EQ(m.log().size(), std::size_t{1});
    CHECK(!m.nextHand());  // hand not over
}

TEST_MAIN()
