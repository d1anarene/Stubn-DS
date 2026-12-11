#include "network_nds.hpp"

// dswifi's arpa/inet.h has no extern "C" of its own.
extern "C" {
#include <arpa/inet.h>
}
#include <dswifi9.h>
#include <nds.h>
#include <netdb.h>
#include <netinet/in.h>
#include <sys/socket.h>

#include <cstring>

namespace home {

namespace {

// Frames (60 per second).
constexpr int kScanFrames = 6 * 60;        // Look for the network this long.
constexpr int kAssociateFrames = 30 * 60;  // WPA2 handshake plus DHCP can be slow.

bool wantsWpa(const Wifi_AccessPoint& ap) {
    return ap.security_type == AP_SECURITY_WPA || ap.security_type == AP_SECURITY_WPA2 ||
           (ap.flags & WFLAG_APDATA_WPA) != 0;
}

}  // namespace

NdsNetwork::NdsNetwork() {
    // DSi mode when possible: only there can dswifi do WPA2. INIT_ONLY:
    // connect ourselves, without blocking for seconds.
    ready_ = Wifi_InitDefault(INIT_ONLY | WIFI_ATTEMPT_DSI_MODE);
}

void NdsNetwork::fail(WifiProblem p) {
    wifi_ = Wifi::Failed;
    problem_ = p;
    phase_ = Phase::Idle;
}

void NdsNetwork::connect(const std::string& ssid, const std::string& password) {
    if (!ready_) {
        fail(WifiProblem::CannotConnect);
        return;
    }
    if (phase_ != Phase::Idle || wifi_ == Wifi::Connected) Wifi_DisconnectAP();
    ssid_ = ssid.substr(0, 32);
    password_ = password;
    problem_ = WifiProblem::None;
    wifi_ = Wifi::Connecting;
    timer_ = 0;
    if (ssid_.empty()) {
        // The networks saved in the console's own Wi-Fi settings.
        if (Wifi_GetData(WIFIGETDATA_NUMWFCAPS, 0, nullptr) <= 0) {
            fail(WifiProblem::NoSettings);
            return;
        }
        Wifi_AutoConnect();
        phase_ = Phase::Associating;
    } else {
        Wifi_ScanMode();
        phase_ = Phase::Scanning;
    }
}

void NdsNetwork::update() {
    if (phase_ == Phase::Idle) {
        // Notice a dropped connection.
        if (wifi_ == Wifi::Connected && Wifi_AssocStatus() != ASSOCSTATUS_ASSOCIATED) {
            fail(WifiProblem::CannotConnect);
        }
        return;
    }
    ++timer_;
    if (phase_ == Phase::Scanning) {
        const int n = Wifi_GetNumAP();
        for (int i = 0; i < n; ++i) {
            Wifi_AccessPoint ap;
            if (Wifi_GetAPData(i, &ap) != WIFI_RETURN_OK) continue;
            if (ap.ssid_len != ssid_.size() ||
                std::memcmp(ap.ssid, ssid_.data(), ssid_.size()) != 0) {
                continue;
            }
            if (wantsWpa(ap) && !isDSiMode()) {
                fail(WifiProblem::NeedsDsi);
                return;
            }
            const bool open = ap.security_type == AP_SECURITY_OPEN && !wantsWpa(ap) &&
                              (ap.flags & WFLAG_APDATA_WEP) == 0;
            const int r = open ? Wifi_ConnectSecureAP(&ap, nullptr, 0)
                               : Wifi_ConnectSecureAP(&ap, password_.data(), password_.size());
            if (r != 0) {
                fail(WifiProblem::CannotConnect);
                return;
            }
            phase_ = Phase::Associating;
            timer_ = 0;
            return;
        }
        if (timer_ > kScanFrames) fail(WifiProblem::NotFound);
        return;
    }
    // Associating
    const int status = Wifi_AssocStatus();
    if (status == ASSOCSTATUS_ASSOCIATED) {
        wifi_ = Wifi::Connected;
        phase_ = Phase::Idle;
    } else if (status == ASSOCSTATUS_CANNOTCONNECT || timer_ > kAssociateFrames) {
        Wifi_DisconnectAP();
        fail(WifiProblem::CannotConnect);
    }
}

std::string NdsNetwork::address() {
    const u32 ip = Wifi_GetIP();  // Network byte order: first octet lowest.
    return std::to_string(ip & 0xFF) + "." + std::to_string((ip >> 8) & 0xFF) + "." +
           std::to_string((ip >> 16) & 0xFF) + "." + std::to_string(ip >> 24);
}

int NdsNetwork::open(const std::string& host, int port) {
    if (wifi_ != Wifi::Connected) return -1;
    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_port = htons(static_cast<u16>(port));
    addr.sin_addr.s_addr = inet_addr(host.c_str());
    if (addr.sin_addr.s_addr == INADDR_NONE) {
        // A name instead of an address: this lookup blocks for a moment, so
        // home.cfg should use IP addresses (see docs/apps/stubn-home.md).
        addrinfo hints{};
        hints.ai_family = AF_INET;
        hints.ai_socktype = SOCK_STREAM;
        addrinfo* found = nullptr;
        if (getaddrinfo(host.c_str(), nullptr, &hints, &found) != 0 || found == nullptr) {
            return -1;
        }
        addr.sin_addr = reinterpret_cast<const sockaddr_in*>(found->ai_addr)->sin_addr;
        freeaddrinfo(found);
    }
    const int s = socket(AF_INET, SOCK_STREAM, 0);
    if (s < 0) return -1;
    unsigned long nonBlocking = 1;
    ioctl(s, FIONBIO, &nonBlocking);
    // Non-blocking: returns at once ("in progress"); connected() polls.
    ::connect(s, reinterpret_cast<const sockaddr*>(&addr), sizeof(addr));
    return s;
}

Network::Io NdsNetwork::connected(int handle) {
    pollfd p{handle, POLLOUT, 0};
    if (poll(&p, 1, 0) <= 0) return Io::Pending;
    if ((p.revents & (POLLERR | POLLHUP | POLLNVAL)) != 0) return Io::Failed;
    int error = 0;
    socklen_t len = sizeof(error);
    if (getsockopt(handle, SOL_SOCKET, SO_ERROR, &error, &len) == 0 && error != 0) {
        return Io::Failed;
    }
    return (p.revents & POLLOUT) != 0 ? Io::Ready : Io::Pending;
}

int NdsNetwork::send(int handle, std::string_view data) {
    pollfd p{handle, POLLOUT, 0};
    if (poll(&p, 1, 0) <= 0) return 0;
    if ((p.revents & (POLLERR | POLLHUP | POLLNVAL)) != 0) return -1;
    const int n = ::send(handle, data.data(), data.size(), 0);
    return n < 0 ? -1 : n;
}

int NdsNetwork::receive(int handle, char* buffer, int size) {
    pollfd p{handle, POLLIN, 0};
    if (poll(&p, 1, 0) <= 0) return -1;
    if ((p.revents & (POLLIN | POLLHUP)) == 0) return (p.revents & POLLERR) != 0 ? -2 : -1;
    const int n = recv(handle, buffer, static_cast<size_t>(size), 0);
    return n < 0 ? -2 : n;
}

void NdsNetwork::close(int handle) {
    closesocket(handle);
}

}  // namespace home
