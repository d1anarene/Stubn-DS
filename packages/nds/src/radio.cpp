#include "stubn/nds/radio.hpp"

#include <dswifi9.h>
#include <nds.h>

#include <cstring>

namespace stubn::nds {

namespace {

constexpr int kClientPacketSize = NdsRadio::kReplyBytes;
constexpr int kHostPacketSize = NdsRadio::kMaxBroadcastBytes;
int broadcastBytes;  // One active radio, set before registering the client handler.

// Packet handlers run outside the main flow (interrupt/thread context), so
// they only copy bytes into these buffers. The main loop reads them inside a
// critical section.
struct ClientMsg {
    int aid;
    std::uint8_t data[kClientPacketSize];
};
constexpr int kQueueSize = 16;
ClientMsg gQueue[kQueueSize];
volatile int gQueueHead = 0;  // written by the handler
int gQueueTail = 0;           // read by the main loop

std::uint8_t gHostPacket[kHostPacketSize];
volatile std::uint32_t gHostPacketSeq = 0;
std::uint32_t gHostPacketRead = 0;

// Up to this many hosts are remembered from scanning.
constexpr int kMaxHosts = 8;
Wifi_AccessPoint gHosts[kMaxHosts];
int gHostCount = 0;

void onClientPacket(Wifi_MPPacketType type, int aid, int base, int len) {
    if (type != WIFI_MPTYPE_REPLY || len < static_cast<int>(kClientPacketSize)) return;
    const int head = gQueueHead;
    if (head - gQueueTail >= kQueueSize) return;  // full: drop, the client resends next frame
    ClientMsg& m = gQueue[head % kQueueSize];
    m.aid = aid;
    Wifi_RxRawReadPacket(static_cast<u32>(base), kClientPacketSize, m.data);
    gQueueHead = head + 1;
}

void onHostPacket(Wifi_MPPacketType type, int base, int len) {
    if (type != WIFI_MPTYPE_CMD || len < broadcastBytes) return;
    Wifi_RxRawReadPacket(static_cast<u32>(base), broadcastBytes, gHostPacket);
    gHostPacketSeq = gHostPacketSeq + 1;
}

// Firmware names are UTF-16LE; keep what our font can show (Latin-1).
std::string latin1FromUtf16(const u16* text, int len) {
    std::string out;
    for (int c = 0; c < len; ++c) {
        u16 ch = text[c];
        if (ch < 0x20) continue;
        if (ch < 0x80) {
            out += static_cast<char>(ch);
        } else if (ch < 0x100) {
            out += static_cast<char>(0xC0 | (ch >> 6));
            out += static_cast<char>(0x80 | (ch & 0x3F));
        }
    }
    return out;
}

}  // namespace

std::string NdsRadio::playerName() const {
    const int len = PersonalData->nameLen < 10 ? PersonalData->nameLen : 10;
    s16 name[10];
    std::memcpy(name, PersonalData->name, sizeof(name));
    u16 chars[10];
    for (int i = 0; i < 10; ++i) chars[i] = static_cast<u16>(name[i]);
    return latin1FromUtf16(chars, len);
}

bool NdsRadio::ensureInit() {
    if (broadcastSize_ <= 0 || broadcastSize_ > kHostPacketSize) return false;
    if (initialised_) {
        if (mode_ == Mode::Off) Wifi_EnableWifi();
        return true;
    }
    // Local multiplayer always runs in DS-compatibility mode, also on a DSi.
    if (!Wifi_InitDefault(INIT_ONLY | WIFI_LOCAL_ONLY)) return false;
    unsigned char mac[6] = {};
    Wifi_GetData(WIFIGETDATA_MACADDRESS, 6, mac);
    std::uint32_t t = 2166136261u;  // FNV-1a over the MAC address
    for (unsigned char b : mac) t = (t ^ b) * 16777619u;
    token_ = t ? t : 1;
    initialised_ = true;
    return true;
}

bool NdsRadio::startHost(int maxClients) {
    if (!ensureInit()) return false;

    if (Wifi_MultiplayerHostMode(maxClients, broadcastSize_, kClientPacketSize) != 0) return false;
    gQueueHead = 0;
    gQueueTail = 0;
    mode_ = Mode::HostStarting;
    return true;
}

void NdsRadio::hostSend(std::span<const std::uint8_t> packet) {
    if (mode_ == Mode::HostStarting) {
        if (!Wifi_LibraryModeReady()) return;
        Wifi_MultiplayerFromClientSetPacketHandler(onClientPacket);
        // Channels 1, 6 and 11 don't overlap; pick one to spread out tables.
        static constexpr int kChannels[] = {1, 6, 11};
        Wifi_SetChannel(kChannels[token_ % 3]);
        Wifi_MultiplayerAllowNewClients(true);
        Wifi_BeaconStart(beacon_, gameId_);
        mode_ = Mode::Host;
        return;
    }
    if (mode_ != Mode::Host) return;
    Wifi_MultiplayerHostCmdTxFrame(packet.data(), packet.size());
}

void NdsRadio::hostReceive(void (*fn)(void*, int, std::span<const std::uint8_t>), void* ctx) {
    if (mode_ != Mode::Host) return;
    while (true) {
        ClientMsg msg;
        int oldIme = enterCriticalSection();
        bool have = gQueueTail != gQueueHead;
        if (have) msg = gQueue[gQueueTail % kQueueSize];
        leaveCriticalSection(oldIme);
        if (!have) return;
        ++gQueueTail;
        fn(ctx, msg.aid, std::span<const std::uint8_t>(msg.data, kClientPacketSize));
    }
}

void NdsRadio::closeLobby() {
    if (mode_ == Mode::Host) Wifi_MultiplayerAllowNewClients(false);
}

bool NdsRadio::startScan() {
    if (!ensureInit()) return false;
    if (Wifi_MultiplayerClientMode(kClientPacketSize) != 0) return false;
    gHostCount = 0;
    mode_ = Mode::ClientStarting;
    return true;
}

int NdsRadio::hosts(std::span<HostInfo> out) {
    if (mode_ == Mode::ClientStarting) {
        if (!Wifi_LibraryModeReady()) return 0;
        Wifi_ScanMode();  // in client mode this lists only DS multiplayer hosts
        mode_ = Mode::Scanning;
    }
    if (mode_ != Mode::Scanning) return 0;

    gHostCount = 0;
    const int total = Wifi_GetNumAP();
    for (int i = 0; i < total && gHostCount < kMaxHosts; ++i) {
        Wifi_AccessPoint ap;
        if (Wifi_GetAPData(i, &ap) != WIFI_RETURN_OK) continue;
        if (!(ap.flags & WFLAG_APDATA_NINTENDO_TAG) || ap.nintendo.game_id != gameId_) continue;
        gHosts[gHostCount++] = ap;
    }
    int n = 0;
    for (; n < gHostCount && n < static_cast<int>(out.size()); ++n) {
        const Wifi_AccessPoint& ap = gHosts[n];
        HostInfo& h = out[static_cast<std::size_t>(n)];
        h.id = n;
        h.players = ap.nintendo.players_current;
        h.maxPlayers = ap.nintendo.players_max;
        h.open = ap.nintendo.allows_connections != 0;
        // The beacon carries the host's firmware name in UTF-16LE.
        h.name = latin1FromUtf16(ap.nintendo.name,
                                 ap.nintendo.name_len < 10 ? ap.nintendo.name_len : 10);
    }
    return n;
}

void NdsRadio::join(int hostId) {
    if (mode_ != Mode::Scanning || hostId < 0 || hostId >= gHostCount) return;
    broadcastBytes = broadcastSize_;
    gHostPacketSeq = 0;
    gHostPacketRead = 0;
    Wifi_MultiplayerFromHostSetPacketHandler(onHostPacket);
    Wifi_ConnectOpenAP(&gHosts[hostId]);
    mode_ = Mode::Joining;
}

Radio::JoinState NdsRadio::joinState() {
    if (mode_ == Mode::Client) return JoinState::Connected;
    if (mode_ != Mode::Joining) return JoinState::Idle;
    switch (Wifi_AssocStatus()) {
        case ASSOCSTATUS_ASSOCIATED:
            mode_ = Mode::Client;
            return JoinState::Connected;
        case ASSOCSTATUS_CANNOTCONNECT:
            mode_ = Mode::Scanning;
            return JoinState::Failed;
        default:
            return JoinState::Connecting;
    }
}

void NdsRadio::clientSend(std::span<const std::uint8_t> packet) {
    // The reply goes out automatically when the next CMD packet arrives.
    if (mode_ == Mode::Client) Wifi_MultiplayerClientReplyTxFrame(packet.data(), packet.size());
}

bool NdsRadio::clientReceive(std::span<std::uint8_t> out) {
    if (mode_ != Mode::Client || out.size() < static_cast<std::size_t>(broadcastSize_))
        return false;
    int oldIme = enterCriticalSection();
    const bool fresh = gHostPacketSeq != gHostPacketRead;
    if (fresh) {
        std::memcpy(out.data(), gHostPacket, broadcastSize_);
        gHostPacketRead = gHostPacketSeq;
    }
    leaveCriticalSection(oldIme);
    return fresh;
}

void NdsRadio::stop() {
    if (!initialised_) return;
    // Leaving host/client mode disconnects everyone; then power down.
    Wifi_IdleMode();
    Wifi_DisableWifi();
    mode_ = Mode::Off;
}

}  // namespace stubn::nds
