#include "wireless.hpp"

namespace raafn {
namespace {
constexpr unsigned kDelay = 3;
constexpr std::uint16_t kProceed = 512;
constexpr std::uint16_t kEdges = 8 | 16 | 64 | 128 | 256 | kProceed;
constexpr std::uint8_t kVersion = 1;
std::uint16_t encode(Intent i, bool proceed) {
    return static_cast<std::uint16_t>(i.forward | i.back << 1 | i.crouch << 2 | i.punch << 3 |
                                      i.kick << 4 | i.block << 5 | i.jump << 6 | i.special << 7 |
                                      i.ultimate << 8 | proceed << 9 | i.running << 10);
}
Intent decode(std::uint16_t v) {
    return {.forward = bool(v & 1),
            .back = bool(v & 2),
            .punch = bool(v & 8),
            .kick = bool(v & 16),
            .jump = bool(v & 64),
            .crouch = bool(v & 4),
            .block = bool(v & 32),
            .special = bool(v & 128),
            .ultimate = bool(v & 256),
            .running = bool(v & 1024)};
}
void put(std::span<std::uint8_t> data, int offset, std::uint32_t value) {
    for (int i = 0; i < 4; ++i) data[offset + i] = static_cast<std::uint8_t>(value >> (8 * i));
}
std::uint32_t get(std::span<const std::uint8_t> data, int offset) {
    std::uint32_t value = 0;
    for (int i = 0; i < 4; ++i) value |= std::uint32_t(data[offset + i]) << (8 * i);
    return value;
}
}  // namespace

std::uint32_t Wireless::checksum(const Fight& fight, const Duel& duel, unsigned ready) {
    // Hash logical fields only, never pointers, padding, local clocks or UI state.
    std::uint32_t sum = 2166136261u;
    auto add = [&](auto v) { sum = (sum ^ static_cast<std::uint32_t>(v)) * 16777619u; };
    add(duel.remaining);
    add(duel.winner);
    add(duel.roundOver);
    add(ready);
    add(fight.superFlash());
    add(fight.superBy());
    add(fight.effect());
    add(fight.effectTicks());
    for (int i = 0; i < 2; ++i) {
        add(duel.wins[i]);
        const auto& f = fight.fighter(i);
        for (const char* c = f.art->id; *c; ++c) add(*c);
        add(f.costume);
        add(f.x);
        add(f.vx);
        add(f.subX);
        add(f.jumpBufferTicks);
        add(f.facingRight);
        add(f.move);
        add(f.moveTick);
        add(f.jumpTick);
        add(f.health);
        add(f.attackDone);
        add(f.bufferedMove);
        add(f.bufferTicks);
        add(f.bufferedSpecial);
        add(f.specialBufferTicks);
        add(f.special);
        add(f.meter);
        add(f.stun);
        add(f.frozen);
        add(f.hidden);
        add(f.cooldown);
        add(f.lunge);
        add(f.shield);
        add(f.dazed);
        add(f.vanished);
        add(f.connected);
        add(f.combo);
        const auto& s = fight.shot(i);
        add(s.active);
        add(s.x);
        add(s.dir);
        add(s.age);
        add(s.kind);
    }
    return sum;
}

void Wireless::start(bool host, int fighter, std::uint32_t seed) {
    stop();
    host_ = host;
    pick_ = fighter;
    if (!radio_ || !radio_->available()) {
        state_ = State::Lost;
        return;
    }
    if (host) {
        if (!radio_->startHost(1)) {
            fail(State::Lost);
            return;
        }
        session_ = (radio_->token() ^ seed * 2654435761u) | 1u;
        state_ = State::Hosting;
    } else if (radio_->startScan()) {
        state_ = State::Scanning;
    } else {
        fail(State::Lost);
    }
}

void Wireless::stop() {
    if (radio_ && state_ != State::Off && state_ != State::Mismatch && state_ != State::Lost)
        radio_->stop();
    *this = Wireless(radio_);
}

void Wireless::fail(State why) {
    if (radio_) radio_->stop();
    state_ = why;
}

int Wireless::scan(std::span<Radio::HostInfo> out) {
    if (state_ != State::Scanning) return 0;
    const int n = radio_->hosts(out);
    int count = 0;
    for (int i = 0; i < n; ++i)
        if (out[i].open) {
            if (i != count) out[count] = out[i];
            ++count;
        }
    return count;
}

void Wireless::join(int id) {
    if (state_ != State::Scanning) return;
    radio_->join(id);
    state_ = State::Joining;
}

void Wireless::pollLobby() {
    if (state_ == State::Joining) {
        if (++idle_ > kTimeout * 2) {
            fail(State::Lost);
            return;
        }
        const auto join = radio_->joinState();
        if (join == Radio::JoinState::Failed || join == Radio::JoinState::Idle) {
            fail(State::Lost);
            return;
        }
        if (join != Radio::JoinState::Connected) return;
    } else if (state_ != State::Hosting)
        return;
    receive();
    if (state_ == State::Playing) {
        idle_ = 0;
        if (host_) radio_->closeLobby();
        return;
    }
    if (session_ && (state_ == State::Joining || state_ == State::Hosting)) send(false);
}

void Wireless::send(bool playing) {
    Packet data{};
    data[0] = 'R';
    data[1] = 'F';
    data[2] = kVersion;
    data[3] = static_cast<std::uint8_t>(pick_ | (playing ? 128 : 0));
    put(data, 4, session_);
    put(data, 8, frame_);
    put(data, 12, checks_[frame_ % 8]);
    for (unsigned i = 0; i < 8; ++i) {
        data[16 + 2 * i] = static_cast<std::uint8_t>(local_[i]);
        data[17 + 2 * i] = static_cast<std::uint8_t>(local_[i] >> 8);
    }
    if (host_)
        radio_->hostSend(data);
    else
        radio_->clientSend(data);
}

void Wireless::receive() {
    if (host_) {
        radio_->hostReceive(
            [](void* context, int, std::span<const std::uint8_t> bytes) {
                static_cast<Wireless*>(context)->accept(bytes);
            },
            this);
    } else {
        Packet data{};
        if (radio_->clientReceive(data)) accept(data);
    }
}

void Wireless::accept(std::span<const std::uint8_t> data) {
    if (data.size() != kBytes || data[0] != 'R' || data[1] != 'F') return;
    if (state_ != State::Hosting && state_ != State::Joining && state_ != State::Playing) return;
    const auto session = get(data, 4);
    if (!session || (session_ && session != session_)) return;
    if (data[2] != kVersion) {
        fail(State::Mismatch);
        return;
    }
    const int pick = data[3] & 127;
    if (pick >= kLegendCount || (opponent_ >= 0 && opponent_ != pick)) return;
    const bool playing = (data[3] & 128) != 0;
    if (state_ != State::Playing) {
        if (!session_ && playing) return;  // A fresh join must see the host's invitation.
        session_ = session;
        opponent_ = pick;
        if (host_ || playing) state_ = State::Playing;
        return;
    }
    if (!playing) return;
    const auto remote = get(data, 8);
    if (remote < remoteFrame_ || remote > frame_ + 4 || remote + 4 < frame_) return;
    if (remote <= frame_ && get(data, 12) != checks_[remote % 8]) {
        fail(State::Mismatch);
        return;
    }
    std::array<std::uint16_t, 8> window{};
    for (unsigned i = 0; i < 8; ++i) {
        if (data[17 + 2 * i] > 7) return;
        window[i] = static_cast<std::uint16_t>(data[16 + 2 * i] | data[17 + 2 * i] << 8);
    }
    remote_ = window;
    remoteFrame_ = remote;
    received_ = true;
}

bool Wireless::exchange(Intent local, bool proceed, const Fight& fight, const Duel& duel,
                        unsigned ready, Step& step) {
    if (state_ != State::Playing) return false;
    const auto input = encode(local, proceed);
    if (!sampled_) {
        checks_[frame_ % 8] = checksum(fight, duel, ready);
        local_[(frame_ + kDelay) % 8] = input | pending_;
        pending_ = 0;
        sampled_ = true;
    } else {
        // Never rewrite an advertised input. Remember taps during a radio stall.
        pending_ |= input & kEdges;
        if (input & 1024) pending_ |= input & 1027;
        if (input & (8 | 16 | 128)) pending_ |= input & 4;
    }
    receive();
    if (state_ != State::Playing) return false;
    send(true);
    if (!received_ || frame_ > remoteFrame_ + kDelay) {
        if (++idle_ >= kTimeout) fail(State::Lost);
        return false;
    }
    idle_ = 0;
    const auto own = local_[frame_ % 8], other = remote_[frame_ % 8];
    step.input[side()] = decode(own);
    step.input[1 - side()] = decode(other);
    step.proceed[side()] = (own & kProceed) != 0;
    step.proceed[1 - side()] = (other & kProceed) != 0;
    ++frame_;
    sampled_ = false;
    return true;
}
}  // namespace raafn
