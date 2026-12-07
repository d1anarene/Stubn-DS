#pragma once

// home.cfg: the devices to show and how to reach them. Written on a computer
// and copied to the SD card (/data/stubn-home/home.cfg), because typing a
// Home Assistant token on the DS would take forever. See
// docs/apps/stubn-home.md for the format.

#include <string>
#include <string_view>
#include <vector>

namespace home {

/// What a device can do, from the Home Assistant domain or the backend.
enum class Kind : unsigned char {
    Switch,  ///< on/off (switch, input_boolean, fan, automation, Shelly)
    Light,   ///< on/off with brightness
    Action,  ///< run once (scene, script, button)
    Sensor,  ///< shows a value (sensor, binary_sensor, everything else)
};

enum class Backend : unsigned char { HomeAssistant, Shelly };

struct Device {
    std::string name;  ///< Empty: use Home Assistant's friendly name.
    std::string room;
    Backend backend = Backend::HomeAssistant;
    Kind kind = Kind::Sensor;
    // Home Assistant
    std::string entity;  ///< e.g. light.stube
    std::string domain;  ///< e.g. light
    // Shelly Gen2+
    std::string host;
    int port = 80;
    int channel = 0;  ///< Switch id
    std::string password;
};

struct Endpoint {
    std::string host;
    int port = 0;
    bool valid() const { return !host.empty() && port > 0; }
};

enum class ConfigProblem : unsigned char {
    None,
    UnknownSection,
    UnknownKey,
    NotHttp,  ///< https:// or another scheme: the DS has no TLS.
    BadAddress,
    BadNumber,
    NoEntity,  ///< [device] with neither entity nor shelly.
    NoServer,  ///< Home Assistant device but no [homeassistant] url/token.
    TooMany,   ///< More devices than the app shows.
    Count,
};

struct ConfigIssue {
    ConfigProblem problem = ConfigProblem::None;
    int line = 0;
};

struct Config {
    static constexpr std::size_t kMaxDevices = 30;

    std::string wifiSsid;  ///< Empty: use the console's own Wi-Fi settings.
    std::string wifiPassword;
    Endpoint server;  ///< Home Assistant
    std::string token;
    std::vector<Device> devices;
    std::vector<ConfigIssue> issues;
};

Config parseConfig(std::string_view text);

/// "http://192.168.1.10:8123" or "192.168.1.10:8123" or "host" (port
/// `defaultPort`). False for https and malformed addresses.
bool parseAddress(std::string_view text, int defaultPort, Endpoint& out, ConfigProblem& problem);

/// Kind for a Home Assistant entity id ("light.stube" -> Light).
Kind kindForEntity(std::string_view entity);

}  // namespace home
